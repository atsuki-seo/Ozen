/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include "schedule.h"

static bool add(ozni_rat a, ozni_rat b, ozni_rat *out) { return ozni_rat_add(a, b, out) == OZNI_OK; }

static ozni_rat later(ozni_rat a, ozni_rat b) { return ozni_rat_cmp(a, b) > 0 ? a : b; }

typedef struct hist {
  uint32_t task;
  uint32_t group;
  uint32_t next;
} hist;

typedef struct state {
  ozni_rat *cook_free;
  ozni_rat *unit_free;
  uint32_t *head;
  uint32_t *owner;
  bool *soaked;
  bool *used;
  hist *hist;
  uint32_t nhist;
  uint32_t hist_cap;
  bool *hot;
  ozni_rat *temp;
  bool *pend;
  ozni_rat *pend_from;
  ozni_rat *pend_temp;
  uint32_t *pend_task;
  uint32_t *pend_level;
} state;

static bool case_matches(const ozni_sched *s, const ozni_sched_case *k, const ozni_sched_mark *m,
                         const ozni_sched_task *l, const ozni_sched_alt *la, uint32_t lg) {
  if (k->when == OZNI_WHEN_SAME_FOOD) {
    return m->food.type != 0 && m->food.type == l->food.type && m->food.state == l->food.state;
  }
  if (k->when == OZNI_WHEN_SAME_TOOL) {
    for (uint32_t i = 0; i < la->nmarks; i++) {
      const ozni_sched_mark *o = &s->marks[la->first_mark + i];
      if (o->group == lg && o->dirt == m->dirt) {
        return true;
      }
    }
    return false;
  }
  return (l->targets & k->bits) != 0;
}

static uint8_t level_between(const ozni_sched *s, const ozni_sched_alt *ea, uint32_t eg, const ozni_sched_task *l,
                             const ozni_sched_alt *la, uint32_t lg, uint32_t *reason) {
  uint8_t best = OZNI_CLEAN_NONE;
  for (uint32_t i = 0; i < ea->nmarks; i++) {
    const ozni_sched_mark *m = &s->marks[ea->first_mark + i];
    if (m->group != eg) {
      continue;
    }
    const ozni_sched_dirt *d = &s->dirts[m->dirt];
    uint32_t c = 0;
    while (c < d->ncases) {
      uint32_t rule = s->cases[d->first_case + c].rule;
      int def = -1, hit = -1;
      for (; c < d->ncases && s->cases[d->first_case + c].rule == rule; c++) {
        const ozni_sched_case *k = &s->cases[d->first_case + c];
        if (k->when == OZNI_WHEN_DEFAULT) {
          def = def < 0 ? k->level : def;
        } else if (hit < 0 && case_matches(s, k, m, l, la, lg)) {
          hit = k->level;
        }
      }
      int lvl = hit >= 0 ? hit : (def >= 0 ? def : OZNI_CLEAN_NONE);
      if (lvl > best) {
        best = (uint8_t)lvl;
        if (reason != nullptr) {
          *reason = m->dirt;
        }
      }
    }
  }
  return best;
}

static const ozni_sched_alt *chosen_alt(const ozni_sched *s, const ozni_sched_task *t) {
  return &s->alts[t->first_alt + t->chosen];
}

static uint8_t unit_need(const ozni_sched *s, const state *st, uint32_t unit, uint32_t ti, const ozni_sched_alt *alt,
                         uint32_t g, uint32_t *reason) {
  if (s->unit_info == nullptr || s->dirts == nullptr) {
    return OZNI_CLEAN_NONE;
  }
  uint8_t best = OZNI_CLEAN_NONE;
  for (uint32_t h = st->head[unit]; h != 0; h = st->hist[h - 1].next) {
    const hist *e = &st->hist[h - 1];
    const ozni_sched_task *other = &s->tasks[e->task];
    uint32_t why = UINT32_MAX;
    uint8_t lvl = s->backward ? level_between(s, alt, g, other, chosen_alt(s, other), e->group, &why)
                              : level_between(s, chosen_alt(s, other), e->group, &s->tasks[ti], alt, g, &why);
    if (lvl > best) {
      best = lvl;
      if (reason != nullptr) {
        *reason = why;
      }
    }
  }
  return best;
}

static bool preheat_start(const ozni_sched *s, const state *st, uint32_t unit, const ozni_sched_group *grp,
                          ozni_rat now, ozni_rat *pre_start) {
  if (!grp->heated || s->unit_info == nullptr ||
      (st->hot[unit] && ozni_rat_cmp(st->temp[unit], grp->temp) >= 0)) {
    return false;
  }
  ozni_rat earliest = ozni_rat_int(0);
  if (ozni_rat_cmp(now, s->unit_info[unit].preheat_hi) > 0 &&
      ozni_rat_sub(now, s->unit_info[unit].preheat_hi, &earliest) != OZNI_OK) {
    earliest = ozni_rat_int(0);
  }
  *pre_start = later(st->unit_free[unit], earliest);
  return true;
}

static uint32_t partner_unit(const ozni_sched *s, uint32_t one_based, uint32_t group) {
  uint32_t task = one_based - 1;
  if (one_based == 0 || task >= s->ntasks || !s->tasks[task].placed) {
    return UINT32_MAX;
  }
  const ozni_sched_alt *alt = &s->alts[s->tasks[task].first_alt + s->tasks[task].chosen];
  return group < alt->ngroups ? s->groups[alt->first_group + group].pick : UINT32_MAX;
}

static bool fit(const ozni_sched *s, const state *st, uint32_t ti, const ozni_sched_alt *alt, ozni_rat now,
                ozni_rat *start, uint32_t *cook) {
  *start = now;
  *cook = 0;
  if (alt->hands && s->cooks > 0) {
    bool found = false;
    ozni_rat best = now;
    for (uint32_t c = 1; c <= s->cooks; c++) {
      ozni_rat at = later(st->cook_free[c], now);
      for (uint32_t pass = 0; pass <= s->nblocks; pass++) {
        for (uint32_t k = 0; k < s->nblocks; k++) {
          ozni_rat end;
          if (!add(at, alt->hi, &end)) {
            return false;
          }
          if (ozni_rat_cmp(at, s->blocks[2 * k + 1]) < 0 && ozni_rat_cmp(end, s->blocks[2 * k]) > 0) {
            at = s->blocks[2 * k + 1];
          }
        }
      }
      if (!found || ozni_rat_cmp(at, best) < 0) {
        best = at;
        *cook = c;
        found = true;
      }
    }
    if (!found) {
      return false;
    }
    *start = best;
  }
  ozni_rat cook_start = *start;
  for (uint32_t g = 0; g < alt->ngroups; g++) {
    ozni_sched_group *grp = &s->groups[alt->first_group + g];
    grp->pick = UINT32_MAX;
    grp->wash = OZNI_CLEAN_NONE;
    ozni_rat best = now;
    uint32_t forced = partner_unit(s, grp->partner, grp->partner_group);
    uint32_t banned = grp->nunits > 1 ? partner_unit(s, grp->ban, grp->ban_group) : UINT32_MAX;
    bool listed = false;
    for (uint32_t u = 0; forced != UINT32_MAX && u < grp->nunits; u++) {
      listed = listed || s->units[grp->first_unit + u] == forced;
    }
    forced = listed ? forced : UINT32_MAX;
    for (uint32_t u = 0; u < grp->nunits; u++) {
      uint32_t unit = s->units[grp->first_unit + u];
      if ((forced != UINT32_MAX && unit != forced) || unit == banned) {
        continue;
      }
      bool taken = st->owner[unit] != 0 && st->owner[unit] != ti + 1;
      for (uint32_t h = 0; h < g; h++) {
        const ozni_sched_group *prev = &s->groups[alt->first_group + h];
        taken = taken || (prev->pick == unit && prev->kind == grp->kind);
      }
      if (taken) {
        continue;
      }
      ozni_rat at = later(st->unit_free[unit], now);
      ozni_rat pre_start = at;
      bool pre = false;
      if (s->backward) {
        if (grp->heated && st->pend[unit] && ozni_rat_cmp(grp->temp, st->pend_temp[unit]) >= 0) {
          at = later(st->pend_from[unit], now);
        }
      } else if (!(forced != UINT32_MAX && grp->cont_after) && preheat_start(s, st, unit, grp, now, &pre_start)) {
        ozni_rat ready;
        if (!add(pre_start, s->unit_info[unit].preheat_hi, &ready)) {
          return false;
        }
        at = later(at, ready);
        pre = true;
      }
      uint8_t wash = forced != UINT32_MAX ? OZNI_CLEAN_NONE : unit_need(s, st, unit, ti, alt, g, nullptr);
      if (wash != OZNI_CLEAN_NONE) {
        at = later(at, cook_start);
        if (!add(at, s->unit_info[unit].clean_hi, &at) ||
            (wash == OZNI_CLEAN_SOAK_WASH && !st->soaked[unit] && !add(at, s->unit_info[unit].soak_hi, &at))) {
          return false;
        }
      }
      int r = grp->pick == UINT32_MAX ? -1 : ozni_rat_cmp(at, best);
      bool reuse = s->reuse_units && r == 0 && wash == grp->wash && st->used[unit] && !st->used[grp->pick];
      if (r < 0 || (r == 0 && wash == OZNI_CLEAN_NONE && grp->wash != OZNI_CLEAN_NONE) || reuse) {
        best = at;
        grp->pick = unit;
        grp->wash = wash;
        grp->preheat = pre;
        grp->pre_start = pre_start;
      }
    }
    if (grp->pick == UINT32_MAX) {
      return false;
    }
    *start = later(*start, best);
  }
  for (uint32_t g = 0; !s->backward && g < alt->ngroups; g++) {
    ozni_sched_group *grp = &s->groups[alt->first_group + g];
    grp->burner_unit = UINT32_MAX;
    for (uint32_t h = 0; grp->on_burner && h < alt->ngroups; h++) {
      const ozni_sched_group *b = &s->groups[alt->first_group + h];
      if (!b->burner || b->pick == UINT32_MAX) {
        continue;
      }
      grp->burner_unit = b->pick;
      ozni_rat ready;
      if (grp->preheat && ozni_rat_cmp(st->unit_free[b->pick], grp->pre_start) > 0) {
        grp->pre_start = st->unit_free[b->pick];
        if (!add(grp->pre_start, s->unit_info[grp->pick].preheat_hi, &ready)) {
          return false;
        }
        *start = later(*start, ready);
      }
    }
  }
  return true;
}

static bool push_extra(ozni_sched *s, ozni_sched_extra e) {
  if (s->nextras >= s->extras_cap) {
    return false;
  }
  s->extras[s->nextras++] = e;
  return true;
}

static bool flush_preheat(ozni_sched *s, state *st, uint32_t unit) {
  const ozni_sched_unit *ui = &s->unit_info[unit];
  ozni_sched_extra e = {.kind = OZNI_EXTRA_PREHEAT, .unit = unit, .sink = UINT32_MAX, .dirt = UINT32_MAX,
                        .task = st->pend_task[unit], .start = st->pend_from[unit], .temp = st->pend_temp[unit],
                        .heat_level = st->pend_level[unit], .burner = UINT32_MAX};
  st->pend[unit] = false;
  return add(e.start, ui->preheat_hi, &e.end_hi) && add(e.start, ui->preheat_lo, &e.end_lo) && push_extra(s, e);
}

static bool heat_unit(ozni_sched *s, state *st, uint32_t ti, const ozni_sched_group *grp, ozni_rat end) {
  uint32_t unit = grp->pick;
  if (s->unit_info == nullptr) {
    return true;
  }
  const ozni_sched_unit *ui = &s->unit_info[unit];
  bool heated = grp->heated;
  if (!s->backward) {
    if (heated && grp->preheat) {
      ozni_sched_extra e = {.kind = OZNI_EXTRA_PREHEAT, .unit = unit, .sink = UINT32_MAX, .dirt = UINT32_MAX,
                            .task = ti, .start = grp->pre_start, .temp = grp->temp, .heat_level = grp->level,
                            .burner = grp->burner_unit};
      if (!add(e.start, ui->preheat_hi, &e.end_hi) || !add(e.start, ui->preheat_lo, &e.end_lo) || !push_extra(s, e)) {
        return false;
      }
      st->temp[unit] = grp->temp;
    }
    st->hot[unit] = heated;
    return true;
  }
  if (st->pend[unit] && !(heated && ozni_rat_cmp(grp->temp, st->pend_temp[unit]) >= 0) && !flush_preheat(s, st, unit)) {
    return false;
  }
  st->pend[unit] = false;
  if (heated) {
    st->pend[unit] = true;
    st->pend_from[unit] = end;
    st->pend_temp[unit] = grp->temp;
    st->pend_level[unit] = grp->level;
    st->pend_task[unit] = ti;
    if (!add(end, ui->preheat_hi, &st->unit_free[unit])) {
      return false;
    }
  }
  return true;
}

static bool clean_unit(ozni_sched *s, state *st, uint32_t ti, uint32_t unit, uint8_t level, uint32_t reason,
                       uint32_t prefer, ozni_rat now, bool *placed) {
  if (ozni_rat_cmp(st->unit_free[unit], now) > 0) {
    return true;
  }
  const ozni_sched_unit *ui = &s->unit_info[unit];
  bool two = level == OZNI_CLEAN_SOAK_WASH;
  bool soak_now = two && (s->backward ? st->soaked[unit] : !st->soaked[unit]);
  if (soak_now) {
    ozni_sched_extra e = {.kind = OZNI_EXTRA_SOAK, .level = level, .unit = unit, .sink = UINT32_MAX, .dirt = reason,
                          .task = ti, .start = now};
    if (!add(now, ui->soak_hi, &e.end_hi) || !add(now, ui->soak_lo, &e.end_lo) || !push_extra(s, e)) {
      return false;
    }
    st->unit_free[unit] = e.end_hi;
    st->owner[unit] = ti + 1;
    st->soaked[unit] = !st->soaked[unit];
    if (!s->backward) {
      *placed = true;
      return true;
    }
    st->head[unit] = 0;
    *placed = true;
    return true;
  }
  uint32_t sink = UINT32_MAX;
  bool any_sink = false;
  for (uint32_t k = 0; k < s->nunits; k++) {
    if (!s->unit_info[k].sink) {
      continue;
    }
    any_sink = true;
    if (sink == UINT32_MAX && ozni_rat_cmp(st->unit_free[k], now) <= 0 && st->owner[k] == 0) {
      sink = k;
    }
  }
  if (any_sink && sink == UINT32_MAX) {
    return true;
  }
  uint32_t cook = 0;
  if (prefer != 0 && ozni_rat_cmp(st->cook_free[prefer], now) <= 0) {
    cook = prefer;
  }
  for (uint32_t c = 1; cook == 0 && c <= s->cooks; c++) {
    if (ozni_rat_cmp(st->cook_free[c], now) <= 0) {
      cook = c;
    }
  }
  if (cook == 0 && s->cooks > 0) {
    return true;
  }
  ozni_sched_extra e = {.kind = level == OZNI_CLEAN_RINSE ? OZNI_EXTRA_RINSE : OZNI_EXTRA_WASH,
                        .level = level,
                        .unit = unit,
                        .sink = sink,
                        .cook = cook,
                        .dirt = reason,
                        .task = ti,
                        .start = now};
  if (!add(now, ui->clean_hi, &e.end_hi) || !add(now, ui->clean_lo, &e.end_lo) || !push_extra(s, e)) {
    return false;
  }
  st->unit_free[unit] = e.end_hi;
  if (sink != UINT32_MAX) {
    st->unit_free[sink] = e.end_hi;
  }
  if (cook != 0) {
    st->cook_free[cook] = e.end_hi;
  }
  st->owner[unit] = ti + 1;
  if (two && s->backward) {
    st->soaked[unit] = true;
  } else {
    st->head[unit] = 0;
    st->soaked[unit] = false;
  }
  *placed = true;
  return true;
}

static bool shares_unit(const ozni_sched *s, const ozni_sched_group *a, const ozni_sched_group *b) {
  for (uint32_t i = 0; i < a->nunits; i++) {
    for (uint32_t j = 0; j < b->nunits; j++) {
      if (s->units[a->first_unit + i] == s->units[b->first_unit + j]) {
        return true;
      }
    }
  }
  return false;
}

static uint8_t first_cost(const ozni_sched *s, uint32_t i, uint32_t j) {
  const ozni_sched_task *ti = &s->tasks[i], *tj = &s->tasks[j];
  const ozni_sched_alt *ai = &s->alts[ti->first_alt], *aj = &s->alts[tj->first_alt];
  uint8_t worst = OZNI_CLEAN_NONE;
  for (uint32_t gi = 0; gi < ai->ngroups; gi++) {
    for (uint32_t gj = 0; gj < aj->ngroups; gj++) {
      if (!shares_unit(s, &s->groups[ai->first_group + gi], &s->groups[aj->first_group + gj])) {
        continue;
      }
      uint8_t lvl = s->backward ? level_between(s, aj, gj, ti, ai, gi, nullptr)
                                : level_between(s, ai, gi, tj, aj, gj, nullptr);
      worst = lvl > worst ? lvl : worst;
    }
  }
  return worst;
}

static bool spend(const ozni_sched *s, uint64_t work) {
  if (s->steps_used == nullptr) {
    return true;
  }
  *s->steps_used += work;
  return *s->steps_used <= s->max_steps;
}

static state alloc_state(ozni_arena *ar, const ozni_sched *s) {
  uint32_t n = s->ntasks;
  state st = {ozni_arena_alloc(ar, (s->cooks + 1) * sizeof *st.cook_free),
              ozni_arena_alloc(ar, (s->nunits + 1) * sizeof *st.unit_free),
              ozni_arena_alloc(ar, (s->nunits + 1) * sizeof *st.head),
              ozni_arena_alloc(ar, (s->nunits + 1) * sizeof *st.owner),
              ozni_arena_alloc(ar, (s->nunits + 1) * sizeof *st.soaked),
              ozni_arena_alloc(ar, (s->nunits + 1) * sizeof *st.used),
              nullptr,
              0,
              0,
              ozni_arena_alloc(ar, (s->nunits + 1) * sizeof *st.hot),
              ozni_arena_alloc(ar, (s->nunits + 1) * sizeof *st.temp),
              ozni_arena_alloc(ar, (s->nunits + 1) * sizeof *st.pend),
              ozni_arena_alloc(ar, (s->nunits + 1) * sizeof *st.pend_from),
              ozni_arena_alloc(ar, (s->nunits + 1) * sizeof *st.pend_temp),
              ozni_arena_alloc(ar, (s->nunits + 1) * sizeof *st.pend_task),
              ozni_arena_alloc(ar, (s->nunits + 1) * sizeof *st.pend_level)};
  uint32_t total_groups = 0;
  for (uint32_t i = 0; i < n; i++) {
    for (uint32_t a = 0; a < s->tasks[i].nalts; a++) {
      total_groups += s->alts[s->tasks[i].first_alt + a].ngroups;
    }
  }
  st.hist_cap = total_groups + 1;
  st.hist = ozni_arena_alloc(ar, st.hist_cap * sizeof *st.hist);
  return st;
}

static bool rank_tasks(const ozni_sched *s, ozni_rat *prio, ozni_rat *best, const uint32_t *dep_first,
                       const uint32_t *dep_count, const uint32_t *deps) {
  uint32_t n = s->ntasks;
  for (uint32_t i = 0; i < n; i++) {
    best[i] = ozni_rat_int(0);
  }
  for (uint32_t k = n; k > 0; k--) {
    uint32_t i = k - 1;
    if (!add(s->alts[s->tasks[i].first_alt].hi, best[i], &prio[i])) {
      return false;
    }
    if (s->rank != nullptr) {
      prio[i] = s->rank[i];
      continue;
    }
    for (uint32_t d = 0; d < dep_count[i]; d++) {
      uint32_t p = deps[dep_first[i] + d];
      if (ozni_rat_cmp(prio[i], best[p]) > 0) {
        best[p] = prio[i];
      }
    }
  }
  return true;
}

static void reset_state(const ozni_sched *s, state *st) {
  for (uint32_t c = 0; c <= s->cooks; c++) {
    st->cook_free[c] = ozni_rat_int(0);
  }
  for (uint32_t u = 0; u <= s->nunits; u++) {
    st->unit_free[u] = ozni_rat_int(0);
    st->head[u] = 0;
    st->owner[u] = 0;
    st->soaked[u] = false;
    st->used[u] = false;
    st->hot[u] = false;
    st->temp[u] = ozni_rat_int(0);
    st->pend[u] = false;
    st->pend_from[u] = ozni_rat_int(0);
    st->pend_temp[u] = ozni_rat_int(0);
    st->pend_task[u] = 0;
    st->pend_level[u] = 0;
  }
}

static uint32_t collect_ready(const ozni_sched *s, ozni_rat now, const uint32_t *dep_first, const uint32_t *dep_count,
                              const uint32_t *deps, uint32_t *ready) {
  uint32_t n = s->ntasks;
  uint32_t nready = 0;
  for (uint32_t i = 0; i < n; i++) {
    if (s->tasks[i].placed) {
      continue;
    }
    bool ok = !s->tasks[i].has_release || ozni_rat_cmp(s->tasks[i].release, now) <= 0;
    for (uint32_t d = 0; d < dep_count[i] && ok; d++) {
      const ozni_sched_task *p = &s->tasks[deps[dep_first[i] + d]];
      ok = p->placed && ozni_rat_cmp(p->end_hi, now) <= 0;
    }
    if (ok && s->tasks[i].cleanup && s->cleanup == OZNI_CLEANUP_AFTER_MEAL && !s->backward) {
      for (uint32_t j = 0; j < n && ok; j++) {
        const ozni_sched_task *o = &s->tasks[j];
        ok = o->cleanup || (o->placed && ozni_rat_cmp(o->end_hi, now) <= 0);
      }
    }
    if (ok) {
      ready[nready++] = i;
    }
  }
  return nready;
}

static void order_ready(const ozni_sched *s, const ozni_rat *prio, uint32_t *ready, bool *defer, uint32_t nready) {
  for (uint32_t r = 0; r < nready; r++) {
    defer[ready[r]] = false;
    for (uint32_t q = 0; q < nready && s->dirts != nullptr; q++) {
      uint32_t i = ready[r], j = ready[q];
      if (i != j && ozni_rat_cmp(prio[i], prio[j]) == 0 && first_cost(s, i, j) != OZNI_CLEAN_NONE &&
          first_cost(s, j, i) == OZNI_CLEAN_NONE) {
        defer[i] = true;
      }
    }
  }
  for (uint32_t r = 1; r < nready; r++) {
    uint32_t i = ready[r], j = r;
    while (j > 0) {
      uint32_t a = ready[j - 1];
      int c = ozni_rat_cmp(prio[a], prio[i]);
      bool first = s->tie_reverse ? s->tasks[a].order > s->tasks[i].order : s->tasks[a].order < s->tasks[i].order;
      if (c > 0 || (c == 0 && defer[a] < defer[i]) || (c == 0 && defer[a] == defer[i] && first)) {
        break;
      }
      ready[j] = a;
      j--;
    }
    ready[j] = i;
  }
}

static bool place_task(ozni_sched *s, state *st, uint32_t ti, ozni_rat now, bool *placed, bool *waking, ozni_rat *wake,
                       uint32_t *left) {
  uint32_t n = s->ntasks;
  ozni_sched_task *t = &s->tasks[ti];
  uint32_t pick = UINT32_MAX, pick_cook = 0;
  ozni_rat pick_start = now, pick_end = now;
  for (uint32_t a = 0; a < t->nalts; a++) {
    const ozni_sched_alt *alt = &s->alts[t->first_alt + a];
    ozni_rat start, end;
    uint32_t cook;
    if (!fit(s, st, ti, alt, now, &start, &cook) || !add(start, alt->hi, &end)) {
      continue;
    }
    if (pick == UINT32_MAX || ozni_rat_cmp(end, pick_end) < 0) {
      pick = a;
      pick_cook = cook;
      pick_start = start;
      pick_end = end;
    }
  }
  if (pick == UINT32_MAX) {
    return true;
  }
  const ozni_sched_alt *alt = &s->alts[t->first_alt + pick];
  uint32_t cook;
  ozni_rat start;
  if (!fit(s, st, ti, alt, now, &start, &cook)) {
    return true;
  }
  bool washing = false;
  for (uint32_t g = 0; g < alt->ngroups; g++) {
    const ozni_sched_group *grp = &s->groups[alt->first_group + g];
    bool seen = false;
    for (uint32_t h = 0; h < g; h++) {
      seen = seen || s->groups[alt->first_group + h].pick == grp->pick;
    }
    if (grp->wash == OZNI_CLEAN_NONE || seen) {
      continue;
    }
    washing = true;
    uint32_t reason = UINT32_MAX;
    unit_need(s, st, grp->pick, ti, alt, g, &reason);
    if (!clean_unit(s, st, ti, grp->pick, grp->wash, reason, pick_cook, now, placed)) {
      return false;
    }
  }
  if (!washing && ozni_rat_cmp(pick_start, now) > 0 && (!*waking || ozni_rat_cmp(pick_start, *wake) < 0)) {
    *wake = pick_start;
    *waking = true;
  }
  if (washing || ozni_rat_cmp(pick_start, now) > 0) {
    return true;
  }
  t->chosen = pick;
  t->start = now;
  if (!add(now, alt->hi, &t->end_hi) || !add(now, alt->lo, &t->end_lo)) {
    return false;
  }
  t->cook = pick_cook;
  t->placed = true;
  *placed = true;
  (*left)--;
  if (pick_cook != 0) {
    st->cook_free[pick_cook] = t->end_hi;
  }
  for (uint32_t u = 0; u < s->nunits; u++) {
    st->owner[u] = st->owner[u] == ti + 1 ? 0 : st->owner[u];
  }
  for (uint32_t g = 0; g < alt->ngroups; g++) {
    const ozni_sched_group *grp = &s->groups[alt->first_group + g];
    uint32_t unit = grp->pick;
    bool seen = false;
    const ozni_sched_group *heat = grp;
    for (uint32_t h = 0; h < alt->ngroups; h++) {
      const ozni_sched_group *other = &s->groups[alt->first_group + h];
      seen = seen || (h < g && other->pick == unit);
      if (other->pick == unit && other->heated) {
        heat = other;
      }
    }
    if (seen) {
      continue;
    }
    st->unit_free[unit] = t->end_hi;
    st->used[unit] = true;
    bool hold = false;
    for (uint32_t h = 0; t->has_hold && h < alt->ngroups && h < 64; h++) {
      hold = hold || (s->groups[alt->first_group + h].pick == unit && (alt->hold_mask >> h & 1) != 0);
    }
    if (hold) {
      st->unit_free[unit] = later(t->end_hi, t->hold_until);
    }
    if (st->nhist < st->hist_cap) {
      st->hist[st->nhist] = (hist){ti, g, st->head[unit]};
      st->head[unit] = ++st->nhist;
    }
    if (!heat_unit(s, st, ti, heat, t->end_hi)) {
      return false;
    }
    if (grp->partner != 0 && grp->partner <= n && !s->tasks[grp->partner - 1].placed) {
      st->owner[unit] = grp->partner;
    }
  }
  return true;
}

static bool next_time(const ozni_sched *s, const state *st, ozni_rat now, bool waking, ozni_rat wake,
                      ozni_rat *next_out) {
  uint32_t n = s->ntasks;
  bool found = false;
  ozni_rat next = now;
  for (uint32_t i = 0; i < n; i++) {
    const ozni_sched_task *t = &s->tasks[i];
    if (t->placed && ozni_rat_cmp(t->end_hi, now) > 0 && (!found || ozni_rat_cmp(t->end_hi, next) < 0)) {
      next = t->end_hi;
      found = true;
    }
  }
  for (uint32_t k = 0; k < s->nextras; k++) {
    const ozni_sched_extra *e = &s->extras[k];
    if (ozni_rat_cmp(e->end_hi, now) > 0 && (!found || ozni_rat_cmp(e->end_hi, next) < 0)) {
      next = e->end_hi;
      found = true;
    }
  }
  for (uint32_t i = 0; i < n; i++) {
    const ozni_sched_task *t = &s->tasks[i];
    if (!t->placed && t->has_release && ozni_rat_cmp(t->release, now) > 0 &&
        (!found || ozni_rat_cmp(t->release, next) < 0)) {
      next = t->release;
      found = true;
    }
  }
  for (uint32_t k = 0; k < s->nblocks; k++) {
    ozni_rat end = s->blocks[2 * k + 1];
    if (ozni_rat_cmp(end, now) > 0 && (!found || ozni_rat_cmp(end, next) < 0)) {
      next = end;
      found = true;
    }
  }
  for (uint32_t u = 0; u < s->nunits; u++) {
    if (ozni_rat_cmp(st->unit_free[u], now) > 0 && (!found || ozni_rat_cmp(st->unit_free[u], next) < 0)) {
      next = st->unit_free[u];
      found = true;
    }
  }
  if (waking && ozni_rat_cmp(wake, now) > 0 && (!found || ozni_rat_cmp(wake, next) < 0)) {
    next = wake;
    found = true;
  }
  *next_out = next;
  return found;
}

static bool run(ozni_arena *ar, ozni_sched *s, const uint32_t *dep_first, const uint32_t *dep_count,
                const uint32_t *deps) {
  uint32_t n = s->ntasks;
  ozni_rat *prio = ozni_arena_alloc(ar, (n + 1) * sizeof *prio);
  ozni_rat *best = ozni_arena_alloc(ar, (n + 1) * sizeof *best);
  uint32_t *ready = ozni_arena_alloc(ar, (n + 1) * sizeof *ready);
  bool *defer = ozni_arena_alloc(ar, (n + 1) * sizeof *defer);
  state st = alloc_state(ar, s);
  if (prio == nullptr || best == nullptr || ready == nullptr || defer == nullptr || st.cook_free == nullptr ||
      st.unit_free == nullptr || st.head == nullptr || st.owner == nullptr || st.soaked == nullptr || st.used == nullptr ||
      st.hist == nullptr || st.hot == nullptr || st.temp == nullptr || st.pend == nullptr || st.pend_from == nullptr ||
      st.pend_temp == nullptr || st.pend_task == nullptr || st.pend_level == nullptr) {
    return false;
  }
  if (!rank_tasks(s, prio, best, dep_first, dep_count, deps)) {
    return false;
  }
  reset_state(s, &st);
  ozni_rat now = ozni_rat_int(0);
  uint32_t left = n;
  uint64_t rounds = 0, limit = (uint64_t)(n + s->nunits + 1) * (n + s->nunits + 1) * 16 + 64;
  while (left > 0) {
    if (++rounds > limit) {
      return false;
    }
    uint32_t nready = collect_ready(s, now, dep_first, dep_count, deps, ready);
    if (!spend(s, (uint64_t)n + (uint64_t)nready * nready)) {
      return false;
    }
    order_ready(s, prio, ready, defer, nready);
    bool placed = false, waking = false;
    ozni_rat wake = now;
    for (uint32_t r = 0; r < nready; r++) {
      if (!place_task(s, &st, ready[r], now, &placed, &waking, &wake, &left)) {
        return false;
      }
    }
    if (left == 0) {
      break;
    }
    if (placed) {
      continue;
    }
    ozni_rat next;
    if (!next_time(s, &st, now, waking, wake, &next)) {
      return false;
    }
    now = next;
  }
  for (uint32_t u = 0; u < s->nunits; u++) {
    if (st.pend[u] && !flush_preheat(s, &st, u)) {
      return false;
    }
  }
  return true;
}

static uint8_t default_level(const ozni_sched *s, uint32_t dirt) {
  const ozni_sched_dirt *d = &s->dirts[dirt];
  uint8_t best = OZNI_CLEAN_NONE;
  uint32_t c = 0;
  while (c < d->ncases) {
    uint32_t rule = s->cases[d->first_case + c].rule;
    int def = -1;
    for (; c < d->ncases && s->cases[d->first_case + c].rule == rule; c++) {
      const ozni_sched_case *k = &s->cases[d->first_case + c];
      def = def < 0 && k->when == OZNI_WHEN_DEFAULT ? k->level : def;
    }
    best = def > best ? (uint8_t)def : best;
  }
  return best;
}

static bool cleanup(ozni_arena *ar, ozni_sched *s) {
  if (s->cleanup == OZNI_CLEANUP_NONE || s->unit_info == nullptr) {
    return true;
  }
  uint32_t n = s->ntasks, nu = s->nunits;
  ozni_rat *unit_free = ozni_arena_alloc(ar, (nu + 1) * sizeof *unit_free);
  ozni_rat *cleaned = ozni_arena_alloc(ar, (nu + 1) * sizeof *cleaned);
  ozni_rat *cook_free = ozni_arena_alloc(ar, (s->cooks + 1) * sizeof *cook_free);
  bool *was_cleaned = ozni_arena_alloc(ar, (nu + 1) * sizeof *was_cleaned);
  bool *used = ozni_arena_alloc(ar, (nu + 1) * sizeof *used);
  uint32_t *reason = ozni_arena_alloc(ar, (nu + 1) * sizeof *reason);
  int *level = ozni_arena_alloc(ar, (nu + 1) * sizeof *level);
  uint32_t *order = ozni_arena_alloc(ar, (n + nu + 1) * sizeof *order);
  if (unit_free == nullptr || cleaned == nullptr || cook_free == nullptr || was_cleaned == nullptr ||
      used == nullptr || reason == nullptr || level == nullptr || order == nullptr) {
    return false;
  }
  ozni_rat serve = ozni_rat_int(0);
  for (uint32_t u = 0; u < nu; u++) {
    unit_free[u] = ozni_rat_int(0);
    was_cleaned[u] = false;
    used[u] = false;
    reason[u] = UINT32_MAX;
    level[u] = -1;
  }
  for (uint32_t c = 0; c <= s->cooks; c++) {
    cook_free[c] = ozni_rat_int(0);
  }
  for (uint32_t k = 0; k < s->nextras; k++) {
    const ozni_sched_extra *e = &s->extras[k];
    unit_free[e->unit] = later(unit_free[e->unit], e->end_hi);
    if (e->sink != UINT32_MAX) {
      unit_free[e->sink] = later(unit_free[e->sink], e->end_hi);
    }
    if (e->cook != 0) {
      cook_free[e->cook] = later(cook_free[e->cook], e->end_hi);
    }
    if (e->kind != OZNI_EXTRA_SOAK && e->kind != OZNI_EXTRA_PREHEAT &&
        (!was_cleaned[e->unit] || ozni_rat_cmp(e->end_hi, cleaned[e->unit]) > 0)) {
      cleaned[e->unit] = e->end_hi;
      was_cleaned[e->unit] = true;
    }
    serve = later(serve, e->end_hi);
  }
  for (uint32_t i = 0; i < n; i++) {
    uint32_t j = i;
    while (j > 0) {
      const ozni_sched_task *a = &s->tasks[order[j - 1]];
      int r = ozni_rat_cmp(a->start, s->tasks[i].start);
      if (r < 0 || (r == 0 && a->order < s->tasks[i].order)) {
        break;
      }
      order[j] = order[j - 1];
      j--;
    }
    order[j] = i;
  }
  for (uint32_t k = 0; k < n; k++) {
    const ozni_sched_task *t = &s->tasks[order[k]];
    const ozni_sched_alt *alt = chosen_alt(s, t);
    if (!t->cleanup) {
      serve = later(serve, t->end_hi);
    }
    if (t->cook != 0) {
      cook_free[t->cook] = later(cook_free[t->cook], t->end_hi);
    }
    for (uint32_t g = 0; g < alt->ngroups; g++) {
      uint32_t u = s->groups[alt->first_group + g].pick;
      unit_free[u] = later(unit_free[u], t->end_hi);
      if (was_cleaned[u] && ozni_rat_cmp(t->start, cleaned[u]) < 0) {
        continue;
      }
      used[u] = true;
      for (uint32_t m = 0; m < alt->nmarks && s->dirts != nullptr; m++) {
        const ozni_sched_mark *mk = &s->marks[alt->first_mark + m];
        int lvl = mk->group == g ? default_level(s, mk->dirt) : -1;
        if (lvl > level[u]) {
          level[u] = lvl;
          reason[u] = mk->dirt;
        }
      }
    }
  }
  if (s->serves_known) {
    serve = s->last_serve;
  }
  ozni_rat floor = s->cleanup == OZNI_CLEANUP_AFTER_MEAL ? serve : ozni_rat_int(0);
  uint32_t washer = UINT32_MAX;
  for (uint32_t u = 0; u < nu && s->cleanup == OZNI_CLEANUP_AFTER_MEAL; u++) {
    washer = washer == UINT32_MAX && s->unit_info[u].dishwasher ? u : washer;
  }
  if (washer != UINT32_MAX) {
    ozni_sched_extra run = {.kind = OZNI_EXTRA_RUN, .level = OZNI_CLEAN_WASH, .unit = washer, .sink = UINT32_MAX,
                            .dirt = UINT32_MAX, .task = UINT32_MAX, .first_tool = s->ntools,
                            .start = later(unit_free[washer], s->serves_known ? s->first_serve : serve)};
    for (uint32_t u = 0; u < nu; u++) {
      if (used[u] && s->unit_info[u].category == OZNI_UNIT_TOOL) {
        s->tools[s->ntools++] = u;
        run.ntools++;
        run.start = later(run.start, unit_free[u]);
        used[u] = false;
      }
    }
    if (run.ntools > 0) {
      const ozni_sched_unit *wi = &s->unit_info[washer];
      if (!add(run.start, wi->clean_hi, &run.end_hi) || !add(run.start, wi->clean_lo, &run.end_lo) ||
          !push_extra(s, run)) {
        return false;
      }
      unit_free[washer] = run.end_hi;
    }
  }
  uint32_t nlist = 0;
  for (uint32_t u = 0; u < nu; u++) {
    uint8_t cat = s->unit_info[u].category;
    bool take = used[u] && (cat == OZNI_UNIT_TOOL ||
                            (cat == OZNI_UNIT_PLACE && ozni_rat_cmp(s->unit_info[u].clean_hi, ozni_rat_int(0)) > 0) ||
                            (cat == OZNI_UNIT_VESSEL && s->cleanup == OZNI_CLEANUP_AFTER_MEAL));
    if (!take) {
      continue;
    }
    uint32_t j = nlist++;
    while (j > 0 && ozni_rat_cmp(unit_free[order[j - 1]], unit_free[u]) > 0) {
      order[j] = order[j - 1];
      j--;
    }
    order[j] = u;
  }
  for (uint32_t k = 0; k < nlist; k++) {
    uint32_t u = order[k];
    const ozni_sched_unit *ui = &s->unit_info[u];
    ozni_rat at = later(unit_free[u], floor);
    bool wipe = ui->category == OZNI_UNIT_PLACE;
    uint8_t lvl = wipe || level[u] < OZNI_CLEAN_WASH ? OZNI_CLEAN_WASH : (uint8_t)level[u];
    if (lvl == OZNI_CLEAN_SOAK_WASH) {
      ozni_sched_extra e = {.kind = OZNI_EXTRA_SOAK, .level = lvl, .unit = u, .sink = UINT32_MAX,
                            .dirt = reason[u], .task = UINT32_MAX, .start = at};
      if (!add(at, ui->soak_hi, &e.end_hi) || !add(at, ui->soak_lo, &e.end_lo) || !push_extra(s, e)) {
        return false;
      }
      at = e.end_hi;
    }
    uint32_t cook = 0;
    for (uint32_t c = 1; c <= s->cooks; c++) {
      if (cook == 0 || ozni_rat_cmp(cook_free[c], cook_free[cook]) < 0) {
        cook = c;
      }
    }
    uint32_t sink = UINT32_MAX;
    for (uint32_t q = 0; q < nu && !wipe; q++) {
      if (s->unit_info[q].sink && (sink == UINT32_MAX || ozni_rat_cmp(unit_free[q], unit_free[sink]) < 0)) {
        sink = q;
      }
    }
    if (cook != 0) {
      at = later(at, cook_free[cook]);
    }
    if (sink != UINT32_MAX) {
      at = later(at, unit_free[sink]);
    }
    ozni_sched_extra e = {.kind = wipe ? OZNI_EXTRA_WIPE : OZNI_EXTRA_WASH,
                          .level = lvl,
                          .unit = u,
                          .sink = sink,
                          .cook = cook,
                          .dirt = wipe ? UINT32_MAX : reason[u],
                          .task = UINT32_MAX,
                          .start = at};
    if (!add(at, ui->clean_hi, &e.end_hi) || !add(at, ui->clean_lo, &e.end_lo) || !push_extra(s, e)) {
      return false;
    }
    unit_free[u] = e.end_hi;
    if (sink != UINT32_MAX) {
      unit_free[sink] = e.end_hi;
    }
    if (cook != 0) {
      cook_free[cook] = e.end_hi;
    }
  }
  if (!s->backward || s->cleanup != OZNI_CLEANUP_BEFORE_MEAL) {
    return true;
  }
  ozni_rat end = s->serve_at;
  for (uint32_t k = 0; k < s->nextras; k++) {
    end = later(end, s->extras[k].end_hi);
  }
  ozni_rat shift;
  if (ozni_rat_sub(end, s->serve_at, &shift) != OZNI_OK) {
    return false;
  }
  for (uint32_t i = 0; i < n; i++) {
    ozni_sched_task *t = &s->tasks[i];
    if (ozni_rat_sub(t->start, shift, &t->start) != OZNI_OK || ozni_rat_sub(t->end_hi, shift, &t->end_hi) != OZNI_OK ||
        ozni_rat_sub(t->end_lo, shift, &t->end_lo) != OZNI_OK) {
      return false;
    }
  }
  for (uint32_t k = 0; k < s->nextras; k++) {
    ozni_sched_extra *e = &s->extras[k];
    if (ozni_rat_sub(e->start, shift, &e->start) != OZNI_OK || ozni_rat_sub(e->end_hi, shift, &e->end_hi) != OZNI_OK ||
        ozni_rat_sub(e->end_lo, shift, &e->end_lo) != OZNI_OK) {
      return false;
    }
  }
  return true;
}

static bool schedule_once(ozni_arena *ar, ozni_sched *s) {
  uint32_t n = s->ntasks;
  uint32_t total = 0, groups = 0;
  for (uint32_t i = 0; i < n; i++) {
    total += s->tasks[i].ndeps;
    for (uint32_t a = 0; a < s->tasks[i].nalts; a++) {
      groups += s->alts[s->tasks[i].first_alt + a].ngroups;
    }
  }
  s->extras_cap = 4 * (groups + 1) + 2 * s->nunits + 8;
  s->extras = ozni_arena_alloc(ar, s->extras_cap * sizeof *s->extras);
  s->nextras = 0;
  s->tools = ozni_arena_alloc(ar, (s->nunits + 1) * sizeof *s->tools);
  s->ntools = 0;
  uint32_t *first = ozni_arena_alloc(ar, (n + 1) * sizeof *first);
  uint32_t *count = ozni_arena_alloc(ar, (n + 1) * sizeof *count);
  uint32_t *deps = ozni_arena_alloc(ar, (total + 1) * sizeof *deps);
  if (first == nullptr || count == nullptr || deps == nullptr || s->extras == nullptr || s->tools == nullptr) {
    return false;
  }
  if (!s->backward) {
    for (uint32_t i = 0; i < n; i++) {
      first[i] = s->tasks[i].first_dep;
      count[i] = s->tasks[i].ndeps;
    }
    return run(ar, s, first, count, s->deps) && cleanup(ar, s);
  }
  for (uint32_t i = 0; i < n; i++) {
    count[i] = 0;
  }
  for (uint32_t i = 0; i < n; i++) {
    for (uint32_t d = 0; d < s->tasks[i].ndeps; d++) {
      count[s->deps[s->tasks[i].first_dep + d]]++;
    }
  }
  uint32_t at = 0;
  for (uint32_t i = 0; i < n; i++) {
    first[i] = at;
    at += count[i];
    count[i] = 0;
  }
  for (uint32_t i = 0; i < n; i++) {
    for (uint32_t d = 0; d < s->tasks[i].ndeps; d++) {
      uint32_t p = s->deps[s->tasks[i].first_dep + d];
      deps[first[p] + count[p]++] = n - 1 - i;
    }
  }
  ozni_sched_task *rev = ozni_arena_alloc(ar, (n + 1) * sizeof *rev);
  uint32_t *rfirst = ozni_arena_alloc(ar, (n + 1) * sizeof *rfirst);
  uint32_t *rcount = ozni_arena_alloc(ar, (n + 1) * sizeof *rcount);
  if (rev == nullptr || rfirst == nullptr || rcount == nullptr) {
    return false;
  }
  for (uint32_t i = 0; i < n; i++) {
    rev[n - 1 - i] = s->tasks[i];
    rfirst[n - 1 - i] = first[i];
    rcount[n - 1 - i] = count[i];
  }
  ozni_sched rs = *s;
  rs.tasks = rev;
  bool *urgent = ozni_arena_alloc(ar, (n + 1) * sizeof *urgent);
  if (urgent == nullptr) {
    return false;
  }
  bool any_urgent = false;
  for (uint32_t j = 0; j < n; j++) {
    urgent[j] = rev[j].has_release;
    any_urgent = any_urgent || urgent[j];
    rev[j].has_release = false;
  }
  if (s->rank != nullptr || any_urgent) {
    ozni_rat *rrank = ozni_arena_alloc(ar, (n + 1) * sizeof *rrank);
    ozni_rat *best = ozni_arena_alloc(ar, (n + 1) * sizeof *best);
    if (rrank == nullptr || best == nullptr) {
      return false;
    }
    ozni_rat lift = ozni_rat_int(1);
    for (uint32_t j = 0; j < n; j++) {
      best[j] = ozni_rat_int(0);
    }
    for (uint32_t k = n; k > 0; k--) {
      uint32_t j = k - 1;
      ozni_rat dur = s->alts[rev[j].first_alt].hi;
      if (!add(lift, dur, &lift) || !add(dur, best[j], &rrank[j])) {
        return false;
      }
      if (s->rank != nullptr) {
        rrank[j] = s->rank[n - 1 - j];
      }
      for (uint32_t d = 0; d < rcount[j]; d++) {
        uint32_t p = deps[rfirst[j] + d];
        urgent[p] = urgent[p] || urgent[j];
        if (ozni_rat_cmp(rrank[j], best[p]) > 0) {
          best[p] = rrank[j];
        }
      }
    }
    for (uint32_t j = 0; j < n; j++) {
      if (urgent[j] && !add(rrank[j], lift, &rrank[j])) {
        return false;
      }
    }
    rs.rank = rrank;
  }
  if (!run(ar, &rs, rfirst, rcount, deps)) {
    return false;
  }
  s->nextras = rs.nextras;
  for (uint32_t i = 0; i < n; i++) {
    const ozni_sched_task *r = &rev[n - 1 - i];
    ozni_sched_task *t = &s->tasks[i];
    if (ozni_rat_sub(s->serve_at, r->end_hi, &t->start) != OZNI_OK ||
        ozni_rat_sub(s->serve_at, r->start, &t->end_hi) != OZNI_OK ||
        !add(t->start, s->alts[t->first_alt + r->chosen].lo, &t->end_lo)) {
      return false;
    }
    t->cook = r->cook;
    t->chosen = r->chosen;
    t->placed = true;
  }
  for (uint32_t k = 0; k < s->nextras; k++) {
    ozni_sched_extra *e = &s->extras[k];
    ozni_rat lo, start, end;
    if (ozni_rat_sub(e->end_lo, e->start, &lo) != OZNI_OK || ozni_rat_sub(s->serve_at, e->end_hi, &start) != OZNI_OK ||
        ozni_rat_sub(s->serve_at, e->start, &end) != OZNI_OK || !add(start, lo, &e->end_lo)) {
      return false;
    }
    e->start = start;
    e->end_hi = end;
    e->task = e->task != UINT32_MAX ? n - 1 - e->task : UINT32_MAX;
  }
  return cleanup(ar, s);
}

typedef struct score {
  bool feasible;
  ozni_rat total;
  ozni_rat metric[OZNI_PREFER_COUNT];
} score;

ozni_rat ozni_schedule_end(const ozni_sched *p) {
  ozni_rat end = ozni_rat_int(0);
  for (uint32_t i = 0; i < p->ntasks; i++) {
    end = later(end, p->tasks[i].end_hi);
  }
  for (uint32_t k = 0; k < p->nextras; k++) {
    end = later(end, p->extras[k].end_hi);
  }
  return end;
}

static ozni_rat plan_start(const ozni_sched *p) {
  ozni_rat start = p->ntasks > 0 ? p->tasks[0].start : ozni_rat_int(0);
  for (uint32_t i = 0; i < p->ntasks; i++) {
    start = ozni_rat_cmp(p->tasks[i].start, start) < 0 ? p->tasks[i].start : start;
  }
  for (uint32_t k = 0; k < p->nextras; k++) {
    start = ozni_rat_cmp(p->extras[k].start, start) < 0 ? p->extras[k].start : start;
  }
  return start;
}

static ozni_rat busy_overlap(ozni_arena *ar, const ozni_sched *p, uint32_t cook, bool waiting, bool *oom) {
  uint32_t n = p->ntasks + p->nextras;
  ozni_rat *pts = ozni_arena_alloc(ar, (2 * n + 1) * sizeof *pts);
  ozni_rat sum = ozni_rat_int(0);
  if (pts == nullptr) {
    *oom = true;
    return sum;
  }
  uint32_t np = 0;
  for (uint32_t i = 0; i < n; i++) {
    bool task = i < p->ntasks;
    uint32_t c = task ? p->tasks[i].cook : p->extras[i - p->ntasks].cook;
    if (waiting && c != cook) {
      continue;
    }
    pts[np++] = task ? p->tasks[i].start : p->extras[i - p->ntasks].start;
    pts[np++] = task ? p->tasks[i].end_hi : p->extras[i - p->ntasks].end_hi;
  }
  for (uint32_t i = 1; i < np; i++) {
    for (uint32_t j = i; j > 0 && ozni_rat_cmp(pts[j - 1], pts[j]) > 0; j--) {
      ozni_rat x = pts[j - 1];
      pts[j - 1] = pts[j];
      pts[j] = x;
    }
  }
  for (uint32_t k = 0; k + 1 < np; k++) {
    ozni_rat mid, len;
    if (ozni_rat_add(pts[k], pts[k + 1], &mid) != OZNI_OK || ozni_rat_cmp(pts[k], pts[k + 1]) == 0) {
      continue;
    }
    uint32_t active = 0;
    for (uint32_t i = 0; i < n; i++) {
      bool task = i < p->ntasks;
      uint32_t c = task ? p->tasks[i].cook : p->extras[i - p->ntasks].cook;
      ozni_rat a = task ? p->tasks[i].start : p->extras[i - p->ntasks].start;
      ozni_rat b = task ? p->tasks[i].end_hi : p->extras[i - p->ntasks].end_hi;
      ozni_rat a2, b2;
      if ((waiting && c != cook) || ozni_rat_add(a, a, &a2) != OZNI_OK || ozni_rat_add(b, b, &b2) != OZNI_OK) {
        continue;
      }
      active += ozni_rat_cmp(a2, mid) < 0 && ozni_rat_cmp(mid, b2) < 0 ? 1 : 0;
    }
    if ((waiting ? active == 0 : active >= 2) && ozni_rat_sub(pts[k + 1], pts[k], &len) == OZNI_OK &&
        ozni_rat_add(sum, len, &len) == OZNI_OK) {
      sum = len;
    }
  }
  return sum;
}

static score score_plan(ozni_arena *ar, const ozni_sched *p, const ozni_sched_policy *pol) {
  score sc = {.feasible = true, .total = ozni_schedule_end(p)};
  if (p->backward) {
    ozni_rat start = plan_start(p);
    if (ozni_rat_sub(ozni_rat_int(0), start, &sc.total) != OZNI_OK) {
      sc.total = ozni_rat_int(0);
    }
  }
  for (uint32_t k = 0; k < pol->nwaits; k++) {
    const ozni_sched_wait *w = &pol->waits[k];
    ozni_rat wait;
    if (w->limited && ozni_rat_sub(pol->serves[w->wave - 1], p->tasks[w->producer].end_hi, &wait) == OZNI_OK &&
        ozni_rat_cmp(wait, w->limit) > 0) {
      sc.feasible = false;
    }
  }
  for (uint32_t k = 0; k < pol->nuses; k++) {
    const ozni_sched_use *u = &pol->uses[k];
    ozni_rat wait;
    if (ozni_rat_sub(p->tasks[u->task].start, p->tasks[u->producer].end_hi, &wait) == OZNI_OK &&
        ozni_rat_cmp(wait, u->limit) > 0) {
      sc.feasible = false;
    }
  }
  uint32_t washes = 0, tools = 0;
  for (uint32_t k = 0; k < p->nextras; k++) {
    washes += p->extras[k].task != UINT32_MAX && p->extras[k].kind != OZNI_EXTRA_WIPE &&
                      p->extras[k].kind != OZNI_EXTRA_PREHEAT
                  ? 1
                  : 0;
  }
  sc.metric[OZNI_PREFER_FEWER_WASHES] = ozni_rat_int(washes);
  ozni_rat idle = ozni_rat_int(0);
  for (uint32_t c = 1; c <= p->cooks; c++) {
    bool any = false;
    ozni_rat first = ozni_rat_int(0), last = ozni_rat_int(0);
    for (uint32_t i = 0; i < p->ntasks + p->nextras; i++) {
      bool task = i < p->ntasks;
      if ((task ? p->tasks[i].cook : p->extras[i - p->ntasks].cook) != c) {
        continue;
      }
      ozni_rat a = task ? p->tasks[i].start : p->extras[i - p->ntasks].start;
      ozni_rat b = task ? p->tasks[i].end_hi : p->extras[i - p->ntasks].end_hi;
      first = !any || ozni_rat_cmp(a, first) < 0 ? a : first;
      last = !any || ozni_rat_cmp(b, last) > 0 ? b : last;
      any = true;
    }
    ozni_rat gap = busy_overlap(ar, p, c, true, pol->oom), sum;
    if (any && ozni_rat_cmp(first, last) < 0 && ozni_rat_add(idle, gap, &sum) == OZNI_OK) {
      idle = sum;
    }
  }
  sc.metric[OZNI_PREFER_LESS_WAITING] = idle;
  for (uint32_t u = 0; u < p->nunits; u++) {
    bool used = false;
    for (uint32_t i = 0; i < p->ntasks && !used && p->unit_info != nullptr; i++) {
      const ozni_sched_alt *alt = &p->alts[p->tasks[i].first_alt + p->tasks[i].chosen];
      for (uint32_t g = 0; g < alt->ngroups; g++) {
        used = used || p->groups[alt->first_group + g].pick == u;
      }
    }
    tools += used && p->unit_info[u].category == OZNI_UNIT_TOOL ? 1 : 0;
  }
  sc.metric[OZNI_PREFER_FEWER_TOOLS] = ozni_rat_int(tools);
  sc.metric[OZNI_PREFER_STEADY_PACE] = busy_overlap(ar, p, 0, false, pol->oom);
  return sc;
}

static bool better(const score *a, const score *b, const ozni_sched_policy *pol) {
  if (a->feasible != b->feasible) {
    return a->feasible;
  }
  int r = ozni_rat_cmp(a->total, b->total);
  if (r != 0) {
    return r < 0;
  }
  for (uint32_t k = 0; k < pol->nprefer; k++) {
    int m = ozni_rat_cmp(a->metric[pol->prefer[k]], b->metric[pol->prefer[k]]);
    if (m != 0) {
      return m < 0;
    }
  }
  return false;
}

static void serve_times(ozni_sched *p, const ozni_sched_policy *pol, ozni_rat *fresh) {
  for (uint32_t w = 1; w <= pol->nwaves; w++) {
    bool any = false;
    ozni_rat at = ozni_rat_int(0), after;
    for (uint32_t i = 0; i < p->ntasks; i++) {
      if (pol->plate_wave[i] == w) {
        at = any ? later(at, p->tasks[i].end_hi) : p->tasks[i].end_hi;
        any = true;
      }
    }
    if (w > 1 && add(fresh[w - 2], pol->gaps[w - 1], &after)) {
      at = any ? later(at, after) : after;
    }
    if (p->backward && w == pol->nwaves) {
      at = p->serve_at;
    }
    fresh[w - 1] = at;
  }
  if (pol->nwaves > 0 && p->cleanup == OZNI_CLEANUP_BEFORE_MEAL) {
    for (uint32_t e = 0; e < p->nextras; e++) {
      if (p->extras[e].task == UINT32_MAX) {
        fresh[pol->nwaves - 1] = later(fresh[pol->nwaves - 1], p->extras[e].end_hi);
      }
    }
  }
}

static bool push_release(ozni_sched_task *tasks, uint32_t r, ozni_rat wait, ozni_rat limit) {
  ozni_rat excess, rel;
  if (ozni_rat_cmp(wait, limit) > 0 && ozni_rat_sub(wait, limit, &excess) == OZNI_OK &&
      add(tasks[r].start, excess, &rel) && (!tasks[r].has_release || ozni_rat_cmp(rel, tasks[r].release) > 0)) {
    tasks[r].release = rel;
    tasks[r].has_release = true;
    return true;
  }
  return false;
}

static bool hold_inputs(ozni_sched *p, const ozni_sched_policy *pol, bool enforce) {
  bool changed = false;
  ozni_sched_task *tasks = p->tasks;
  for (uint32_t k = 0; k < pol->nwaits; k++) {
    const ozni_sched_wait *w = &pol->waits[k];
    ozni_rat at = pol->serves[w->wave - 1], wait;
    if (enforce && w->limited && ozni_rat_sub(at, tasks[w->producer].end_hi, &wait) == OZNI_OK) {
      changed = push_release(tasks, w->producer, wait, w->limit) || changed;
    }
    if (w->warm && (!tasks[w->producer].has_hold || ozni_rat_cmp(tasks[w->producer].hold_until, at) != 0)) {
      tasks[w->producer].hold_until = at;
      tasks[w->producer].has_hold = true;
      changed = true;
    }
  }
  for (uint32_t k = 0; enforce && k < pol->nuses; k++) {
    const ozni_sched_use *u = &pol->uses[k];
    ozni_rat wait;
    if (ozni_rat_sub(tasks[u->task].start, tasks[u->producer].end_hi, &wait) == OZNI_OK) {
      changed = push_release(tasks, u->producer, wait, u->limit) || changed;
    }
  }
  return changed;
}

static int settle(ozni_arena *ar, ozni_sched *p, const ozni_sched_policy *pol, bool enforce, ozni_rat *blocks) {
  ozni_sched_task *tasks = p->tasks;
  ozni_rat *serves = pol->serves, *fresh = ozni_arena_alloc(ar, (pol->nwaves + 1) * sizeof *fresh);
  uint32_t nwaves = pol->nwaves, nblocks = 0;
  bool known = false;
  if (fresh == nullptr) {
    *pol->oom = true;
    return OZNI_SCHED_FAILED;
  }
  for (uint32_t i = 0; i < p->ntasks; i++) {
    tasks[i] = pol->tmpl[i];
  }
  for (uint32_t iter = 0; iter < 8; iter++) {
    for (uint32_t i = 0; i < p->ntasks; i++) {
      ozni_sched_task keep = tasks[i];
      tasks[i] = pol->tmpl[i];
      tasks[i].release = keep.release;
      tasks[i].has_release = keep.has_release;
      tasks[i].hold_until = keep.hold_until;
      tasks[i].has_hold = keep.has_hold;
    }
    p->blocks = blocks;
    p->nblocks = nblocks;
    p->serves_known = known && nwaves > 0;
    p->first_serve = nwaves > 0 ? serves[0] : ozni_rat_int(0);
    p->last_serve = nwaves > 0 ? serves[nwaves - 1] : ozni_rat_int(0);
    if (!schedule_once(ar, p)) {
      return OZNI_SCHED_OUT_OF_FUEL;
    }
    bool changed = !known;
    serve_times(p, pol, fresh);
    for (uint32_t w = 0; w < nwaves; w++) {
      changed = changed || ozni_rat_cmp(fresh[w], serves[w]) != 0;
      serves[w] = fresh[w];
    }
    known = true;
    uint32_t nb = 0;
    for (uint32_t w = 0; !p->backward && w + 1 < nwaves; w++) {
      ozni_rat end;
      if (ozni_rat_cmp(pol->gaps[w + 1], ozni_rat_int(0)) > 0 && add(serves[w], pol->gaps[w + 1], &end)) {
        changed = changed || nb >= nblocks || ozni_rat_cmp(blocks[2 * nb], serves[w]) != 0 ||
                  ozni_rat_cmp(blocks[2 * nb + 1], end) != 0;
        blocks[2 * nb] = serves[w];
        blocks[2 * nb + 1] = end;
        nb++;
      }
    }
    changed = changed || nb != nblocks;
    nblocks = nb;
    changed = hold_inputs(p, pol, enforce) || changed;
    if (!changed) {
      break;
    }
  }
  return OZNI_SCHED_PLANNED;
}

static int pull_forward(ozni_arena *ar, ozni_sched *p, const ozni_sched_policy *pol, ozni_rat *blocks, ozni_rat *rank,
                        ozni_rat *prev_rank) {
  uint32_t n = p->ntasks;
  bool rank_valid = false, prev_valid = false, reverting = false;
  ozni_rat prev_total = ozni_rat_int(0);
  for (uint32_t round = 0;; round++) {
    p->rank = rank_valid ? rank : nullptr;
    int status = settle(ar, p, pol, true, blocks);
    if (status != OZNI_SCHED_PLANNED || reverting) {
      return status;
    }
    ozni_rat now_total = ozni_schedule_end(p);
    if (round > 0 && ozni_rat_cmp(now_total, prev_total) >= 0) {
      rank_valid = prev_valid;
      for (uint32_t i = 0; i < n; i++) {
        rank[i] = prev_rank[i];
      }
      reverting = true;
      continue;
    }
    if (round == 8) {
      return OZNI_SCHED_PLANNED;
    }
    prev_total = now_total;
    prev_valid = rank_valid;
    for (uint32_t i = 0; i < n; i++) {
      prev_rank[i] = rank[i];
      rank[i] = p->tasks[i].end_hi;
    }
    p->rank = rank;
    p->backward = true;
    p->serve_at = now_total;
    p->nblocks = 0;
    for (uint32_t i = 0; i < n; i++) {
      p->tasks[i] = pol->tmpl[i];
    }
    bool ok = schedule_once(ar, p);
    p->backward = false;
    p->serve_at = ozni_rat_int(0);
    if (!ok) {
      rank_valid = prev_valid;
      for (uint32_t i = 0; i < n; i++) {
        rank[i] = prev_rank[i];
      }
      reverting = true;
      continue;
    }
    for (uint32_t i = 0; i < n; i++) {
      if (ozni_rat_sub(now_total, p->tasks[i].start, &rank[i]) != OZNI_OK) {
        return OZNI_SCHED_FAILED;
      }
    }
    rank_valid = true;
  }
}

int ozni_schedule_best(ozni_arena *ar, ozni_sched *p, const ozni_sched_policy *pol) {
  ozni_rat *blocks = ozni_arena_alloc(ar, (2 * (size_t)pol->nwaves + 1) * sizeof *blocks);
  ozni_rat *rank = ozni_arena_alloc(ar, (p->ntasks + 1) * sizeof *rank);
  ozni_rat *prev_rank = ozni_arena_alloc(ar, (p->ntasks + 1) * sizeof *prev_rank);
  if (blocks == nullptr || rank == nullptr || prev_rank == nullptr) {
    *pol->oom = true;
    return OZNI_SCHED_FAILED;
  }
  score best_score = {0};
  uint32_t best = 0;
  int status = OZNI_SCHED_PLANNED;
  for (uint32_t attempt = 0; attempt <= 6 && status == OZNI_SCHED_PLANNED; attempt++) {
    uint32_t pick = attempt == 6 ? best : attempt;
    p->tie_reverse = pick == 1 || pick == 3;
    p->reuse_units = pick == 2 || pick == 3;
    p->rank = nullptr;
    if (pick == 4 && (pol->nwaves > 1 || pol->constrained || p->backward)) {
      continue;
    }
    status = pick == 4 ? pull_forward(ar, p, pol, blocks, rank, prev_rank) : settle(ar, p, pol, pick != 5, blocks);
    if (status != OZNI_SCHED_PLANNED || attempt == 6) {
      break;
    }
    score sc = score_plan(ar, p, pol);
    if (attempt == 0 || better(&sc, &best_score, pol)) {
      best_score = sc;
      best = pick;
    }
  }
  p->blocks = nullptr;
  p->nblocks = 0;
  return status;
}
