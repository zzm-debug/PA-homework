#include "monitor/monitor.h"
#include "monitor/expr.h"
#include "monitor/watchpoint.h"
#include "cpu/reg.h"
#include "nemu.h"

#include <stdlib.h>
#include <readline/readline.h>
#include <readline/history.h>

void cpu_exec(uint64_t);

/* We use the `readline' library to provide more flexibility to read from stdin. */
char* rl_gets() {
  static char *line_read = NULL;

  if (line_read) {
    free(line_read);
    line_read = NULL;
  }

  line_read = readline("(nemu) ");

  if (line_read && *line_read) {
    add_history(line_read);
  }

  return line_read;
}

static int cmd_c(char *args) {
  cpu_exec(-1);
  return 0;
}

static int cmd_q(char *args) {
  return -1;
}

static int cmd_help(char *args);

static int cmd_si(char *args) {
  int steps = 1;
  if (args != NULL) {
    steps = atoi(args);
  }
  if (steps <= 0) steps = 1;
  cpu_exec(steps);
  return 0;
}

static int cmd_info(char *args) {
  if (args == NULL) {
    printf("Usage: info r - show registers\n");
    printf("       info w - show watchpoints\n");
    return 0;
  }

  if (strcmp(args, "r") == 0) {
    isa_reg_display();
  }
  else if (strcmp(args, "w") == 0) {
    watchpoint_display();
  }
  else {
    printf("Unknown info command '%s'\n", args);
  }
  return 0;
}

static int cmd_x(char *args) {
  if (args == NULL) {
    printf("Usage: x N EXPR - evaluate EXPR and display N consecutive 4 bytes in memory\n");
    return 0;
  }

  char *expr_str = NULL;
  int N = strtol(args, &expr_str, 10);

  if (expr_str == args) {
    printf("Invalid N\n");
    return 0;
  }

  while (*expr_str == ' ') {
    expr_str++;
  }

  if (*expr_str == '\0') {
    printf("Invalid expression\n");
    return 0;
  }

  if (N <= 0) {
    printf("Invalid N\n");
    return 0;
  }

  bool success = true;
  rtlreg_t addr = expr(expr_str, &success);
  if (!success) { printf("Invalid expression\n"); return 0; }
  if (N <= 0) { printf("Invalid N\n"); return 0; }

  const uint32_t PMEM_SIZE = 128 * 1024 * 1024;   
  const uint32_t READ_LEN = 4;

  for (int i = 0; i < N; i++) {
    uint32_t cur = addr + i * READ_LEN;

    if (cur > PMEM_SIZE - READ_LEN) {
      printf("Address 0x%08x is out of bound\n", cur);
      return 0;
    }

    printf("0x%08x: 0x%08x\n", cur, vaddr_read(cur, READ_LEN));
  }
  return 0;
}

static int cmd_p(char *args) {
  if (args == NULL) {
    printf("Usage: p EXPR - evaluate EXPR and display the result\n");
    return 0;
  }
  
  bool success = true;
  rtlreg_t result = expr(args, &success);
  if (!success) { printf("Invalid expression\n"); return 0; }
  printf("Result: %d (0x%08x)\n", result, result);
  return 0;
}

static int cmd_w(char *args) {
  if (args == NULL) {
    printf("Usage: w EXPR - set a watchpoint for EXPR\n");
    return 0;
  }

  WP *wp = new_wp();
  if (wp == NULL) {
    printf("Failed to create a new watchpoint\n");
    return 0;
  }
  
  bool success = true;
  strncpy(wp->expr, args, sizeof(wp->expr) - 1);
  wp->expr[sizeof(wp->expr) - 1] = '\0';
  wp->value = expr(args, &success);
  if (!success) {
    printf("Invalid expression for watchpoint\n");
    free_wp(wp);
    return 0;
  }

  printf("Watchpoint %d: %s\n", wp->NO, wp->expr);
  return 0;
}

static int cmd_d(char *args) {
  if (args == NULL) {
    printf("Usage: d N - delete watchpoint N\n");
    return 0;
  }

  int N = atoi(args);
  if (delete_wp(N) < 0) {
    printf("Failed to delete watchpoint %d\n", N);
  } else {
    printf("Deleted watchpoint %d\n", N);
  }
  return 0;
}


static struct {
  char *name;
  char *description;
  int (*handler) (char *);
} cmd_table [] = {
  { "help", "Display informations about all supported commands", cmd_help },
  { "c", "Continue the execution of the program", cmd_c },
  { "q", "Exit NEMU", cmd_q },
  { "si", "Step into instruction N times. The default value of N is 1.", cmd_si },
  { "info", "Show information about registers or watchpoints. Usage: info r - show registers; info w - show watchpoints", cmd_info },
  { "x", "Evaluate EXPR and display N consecutive 4 bytes in memory. Usage: x N EXPR", cmd_x },
  { "p", "Evaluate EXPR and display the result. Usage: p EXPR", cmd_p },
  { "w", "Set a watchpoint for EXPR. Usage: w EXPR", cmd_w },
  { "d", "Delete watchpoint N. Usage: d N", cmd_d },

  /* TODO: Add more commands */

};

#define NR_CMD (sizeof(cmd_table) / sizeof(cmd_table[0]))

static int cmd_help(char *args) {
  /* extract the first argument */
  char *arg = strtok(NULL, " ");
  int i;

  if (arg == NULL) {
    /* no argument given */
    for (i = 0; i < NR_CMD; i ++) {
      printf("%s - %s\n", cmd_table[i].name, cmd_table[i].description);
    }
  }
  else {
    for (i = 0; i < NR_CMD; i ++) {
      if (strcmp(arg, cmd_table[i].name) == 0) {
        printf("%s - %s\n", cmd_table[i].name, cmd_table[i].description);
        return 0;
      }
    }
    printf("Unknown command '%s'\n", arg);
  }
  return 0;
}

void ui_mainloop(int is_batch_mode) {
  if (is_batch_mode) {
    cmd_c(NULL);
    return;
  }

  while (1) {
    char *str = rl_gets();
    char *str_end = str + strlen(str);

    /* extract the first token as the command */
    char *cmd = strtok(str, " ");
    if (cmd == NULL) { continue; }

    /* treat the remaining string as the arguments,
     * which may need further parsing
     */
    char *args = cmd + strlen(cmd) + 1;
    if (args >= str_end) {
      args = NULL;
    }

#ifdef HAS_IOE
    extern void sdl_clear_event_queue(void);
    sdl_clear_event_queue();
#endif

    int i;
    for (i = 0; i < NR_CMD; i ++) {
      if (strcmp(cmd, cmd_table[i].name) == 0) {
        if (cmd_table[i].handler(args) < 0) { return; }
        break;
      }
    }

    if (i == NR_CMD) { printf("Unknown command '%s'\n", cmd); }
  }
}
