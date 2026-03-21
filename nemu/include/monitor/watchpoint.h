#ifndef __WATCHPOINT_H__
#define __WATCHPOINT_H__

#include "common.h"

typedef struct watchpoint {
  int NO;
  struct watchpoint *next;

  /* TODO: Add more members if necessary */
  char expr[32];
  bool is_valid;
  uint32_t value;  //保存上一次的值

} WP;

WP* new_wp();
void free_wp(WP *wp);
void init_wp_pool();
bool check_wp();
int delete_wp(int no);
void watchpoint_display() ;


#endif
