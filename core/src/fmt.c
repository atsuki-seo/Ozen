/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include <string.h>

#include "ast.h"
#include "buf.h"
#include "intern.h"
#include "text.h"

typedef struct fmt {
  ozni_ctx *c;
  const ozni_ast *ast;
  const char *src;
  ozni_buf *b;
} fmt;

static const ozni_node *nd(const fmt *f, ozni_index i) { return ozni_node_get(f->ast, i); }

static void put_span(fmt *f, const ozni_node *n) {
  if (n->span.end > n->span.start) {
    ozni_buf_put(f->b, f->src + n->span.start, n->span.end - n->span.start);
  }
}

static void put_expr(fmt *f, ozni_index i);

static void put_call(fmt *f, const ozni_node *n) {
  const ozni_node *callee = nd(f, n->first);
  bool call_form = callee != nullptr && callee->span.start == n->span.start && callee->next != 0;
  if (!call_form) {
    put_span(f, n);
    return;
  }
  put_expr(f, callee->next);
  ozni_buf_puts(f->b, " |> ");
  put_span(f, callee);
  bool any = false;
  for (ozni_index a = nd(f, callee->next)->next; a != 0; a = nd(f, a)->next) {
    if (nd(f, a)->kind == OZNI_N_Annotation) {
      continue;
    }
    ozni_buf_puts(f->b, any ? ", " : "(");
    any = true;
    put_expr(f, a);
  }
  if (any) {
    ozni_buf_puts(f->b, ")");
  }
}

static void put_expr(fmt *f, ozni_index i) {
  const ozni_node *n = nd(f, i);
  if (n == nullptr) {
    return;
  }
  if (n->kind == OZNI_N_Call && n->first != 0) {
    put_call(f, n);
    return;
  }
  put_span(f, n);
}

static void put_indent(fmt *f, unsigned n) {
  for (unsigned k = 0; k < n; k++) {
    ozni_buf_puts(f->b, "  ");
  }
}

static void put_stmt(fmt *f, ozni_index i, unsigned indent) {
  const ozni_node *n = nd(f, i);
  if (n == nullptr) {
    return;
  }
  put_indent(f, indent);
  if (n->kind == OZNI_N_Let && n->first != 0) {
    ozni_buf_puts(f->b, "let ");
    ozni_str name = ozni_intern_get(f->c->names, n->text);
    ozni_buf_put(f->b, name.p, name.len);
    ozni_buf_puts(f->b, " = ");
    put_expr(f, n->first);
    for (ozni_index a = nd(f, n->first)->next; a != 0; a = nd(f, a)->next) {
      if (nd(f, a)->kind == OZNI_N_Annotation) {
        ozni_buf_puts(f->b, " ");
        put_span(f, nd(f, a));
      }
    }
    ozni_buf_puts(f->b, "\n");
    return;
  }
  if (n->kind == OZNI_N_Ingredients || n->kind == OZNI_N_Block) {
    put_span(f, n);
    ozni_buf_puts(f->b, "\n");
    return;
  }
  put_span(f, n);
  ozni_buf_puts(f->b, "\n");
}

static void put_block(fmt *f, ozni_index i, unsigned indent) {
  const ozni_node *n = nd(f, i);
  put_indent(f, indent);
  ozni_buf_puts(f->b, "{\n");
  for (ozni_index c = n->first; c != 0; c = nd(f, c)->next) {
    put_stmt(f, c, indent + 1);
  }
  put_indent(f, indent);
  ozni_buf_puts(f->b, "}\n");
}

bool ozni_format_ast(ozni_ctx *c, const ozni_ast *ast, ozni_buf *b) {
  fmt f = {.c = c, .ast = ast, .src = c->srcs[0].text, .b = b};
  const ozni_node *root = nd(&f, ast->root);
  if (root == nullptr) {
    return false;
  }
  for (ozni_index d = root->first; d != 0; d = nd(&f, d)->next) {
    const ozni_node *n = nd(&f, d);
    if (n->kind == OZNI_N_Recipe || n->kind == OZNI_N_Menu) {
      ozni_index block = 0;
      for (ozni_index ch = n->first; ch != 0; ch = nd(&f, ch)->next) {
        if (nd(&f, ch)->kind == OZNI_N_Block) {
          block = ch;
        }
      }
      if (block != 0) {
        ozni_buf_put(b, f.src + n->span.start, nd(&f, block)->span.start - n->span.start);
        put_block(&f, block, 0);
      } else {
        put_span(&f, n);
        ozni_buf_puts(b, "\n");
      }
    } else {
      put_span(&f, n);
      ozni_buf_puts(b, "\n");
    }
  }
  return !b->failed;
}
