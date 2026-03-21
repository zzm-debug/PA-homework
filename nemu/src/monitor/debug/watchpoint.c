#include "monitor/watchpoint.h"
#include "monitor/expr.h"

#define NR_WP 32

static WP wp_pool[NR_WP];
static WP *head, *free_;

void init_wp_pool() {
  int i;
  for (i = 0; i < NR_WP; i ++) {
    wp_pool[i].NO = i;
    wp_pool[i].next = &wp_pool[i + 1];
  }
  wp_pool[NR_WP - 1].next = NULL;

  head = NULL;
  free_ = wp_pool;
}

/* TODO: Implement the functionality of watchpoint */
WP* new_wp() {
  if (free_ == NULL) {
    Assert(0,"No free watchpoint!\n");
    return NULL;
  }
  WP *wp = free_;
  free_ = free_->next;
  wp->next = head;
  head = wp;
  return wp;
}

void free_wp(WP *wp) {
  WP *p = head, *prev = NULL;
  while (p != NULL) {
    if (p == wp) {
      if (prev == NULL) {
        head = p->next;
      } else {
        prev->next = p->next;
      }
      p->next = free_;
      free_ = p;
      return;
    }
    prev = p;
    p = p->next;
  }
  Assert(0,"Watchpoint not found!\n");
}

int delete_wp(int no) {
  WP *p = head, *prev = NULL;
  while (p != NULL) {
    if (p->NO == no) {
      if (prev == NULL) {
        head = p->next;
      } else {
        prev->next = p->next;
      }
      p->next = free_;
      free_ = p;
      return 0;
    }
    prev = p;
    p = p->next;
  }
  Assert(0,"Watchpoint %d not found!\n", no);
  return -1;
}

void watchpoint_display() {
  WP *p = head;
  while (p != NULL) {
    printf("Watchpoint %d: %s = %d\n", p->NO, p->expr, p->value);
    p = p->next;
  }
}

bool check_wp() {
  WP *p = head;
  bool changed = false;
  while (p != NULL) {
    bool success = true;
    uint32_t new_value = expr(p->expr, &success);
    if (!success) {
      Assert(0,"Wrong watchpoint expression: %s\n", p->expr);
    }
    if (new_value != p->value) {
      printf("Watchpoint %d: %s changed from %d to %d\n", p->NO, p->expr, p->value, new_value);
      p->value = new_value;
      changed = true;
    }
    p = p->next;
  }
  return changed;
}