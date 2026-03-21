#include "nemu.h"

/* We use the POSIX regex functions to process regular expressions.
 * Type 'man regex' for more information about POSIX regex functions.
 */
#include <sys/types.h>
#include <regex.h>

enum {
  TK_NOTYPE = 256, TK_EQ,TK_HEX,TK_DEC,TK_REG, TK_AND, TK_OR, TK_SHL, TK_SHR,
  TK_NEQ, TK_GT, TK_LT, TK_GE, TK_LE

  /* TODO: Add more token types */

};

static struct rule {
  char *regex;
  int token_type;
} rules[] = {

  /* TODO: Add more rules.
   * Pay attention to the precedence level of different rules.
   */

  {" +", TK_NOTYPE},    // spaces
  {"\\+", '+'},         // plus
  {"==", TK_EQ},         // equal
    {"\\*", '*'},         // multiply
  {"\\/", '/'},         // divide
  {"\\(", '('},         // left parenthese
  {"\\)", ')'},         // right parenthese
  {"0[xX][0-9a-fA-F]+", TK_HEX},  // hexadecimal number
  {"[0-9]+", TK_DEC},              // decimal number
  {"\\$[a-zA-Z]+", TK_REG},              // register
  {"\\-", '-'},          // minus
  {"\\!", '!'},          // not
  {"&&", TK_AND},        // and
  {"\\|\\|", TK_OR},      // or
  {"\\&", '&'},          // bitwise and
  {"\\|", '|'},          // bitwise or
  {"\\^", '^'},          // bitwise xor
  {"\\~", '~'},          // bitwise not
  {"<<", TK_SHL},        // shift left
  {">>", TK_SHR},         // shift right
  {"!=", TK_NEQ},        // not equal
  {">", TK_GT},          // greater than
  {"<", TK_LT},           // less than
  {">=", TK_GE},         // greater than or equal
  {"<=", TK_LE},          // less than or equal
  
};

#define NR_REGEX (sizeof(rules) / sizeof(rules[0]) )

static regex_t re[NR_REGEX];

/* Rules are used for many times.
 * Therefore we compile them only once before any usage.
 */
void init_regex() {
  int i;
  char error_msg[128];
  int ret;

  for (i = 0; i < NR_REGEX; i ++) {
    ret = regcogmp(&re[i], rules[i].regex, REG_EXTENDED);
    if (ret != 0) {
      regerror(ret, &re[i], error_msg, 128);
      panic("regex compilation failed: %s\n%s", error_msg, rules[i].regex);
    }
  }
}

typedef struct token {
  int type;
  char str[32];
} Token;

Token tokens[32];
int nr_token;

static bool make_token(char *e) {
  int position = 0;
  int i;
  regmatch_t pmatch;

  nr_token = 0;

  while (e[position] != '\0') {
    /* Try all rules one by one. */
    for (i = 0; i < NR_REGEX; i ++) {
      if (regexec(&re[i], e + position, 1, &pmatch, 0) == 0 && pmatch.rm_so == 0) {
        char *substr_start = e + position;
        int substr_len = pmatch.rm_eo;

        Log("match rules[%d] = \"%s\" at position %d with len %d: %.*s",
            i, rules[i].regex, position, substr_len, substr_len, substr_start);
        position += substr_len;

        /* TODO: Now a new token is recognized with rules[i]. Add codes
         * to record the token in the array `tokens'. For certain types
         * of tokens, some extra actions should be performed.
         */

        switch (rules[i].token_type) {
          case TK_NOTYPE: break;
          case TK_HEX:
          case TK_DEC:
            tokens[nr_token].type = rules[i].token_type;
            Assert(substr_len < 32,"Buffer overflow of input token");
            strncpy(tokens[nr_token].str, substr_start, substr_len);
            tokens[nr_token].str[substr_len] = '\0';
            nr_token ++;
            break;
          case TK_REG:
            tokens[nr_token].type = rules[i].token_type;
            Assert(substr_len < 32,"Buffer overflow of input token");
            strncpy(tokens[nr_token].str, substr_start + 1, substr_len - 1);
            tokens[nr_token].str[substr_len - 1] = '\0';
            nr_token ++;
            break;
          case '+':
          case '-':
          case '*':
          case '/':
          case '(':
          case ')':
          case '!':
          case '&':
          case '|':
          case '^':
          case '~':
          case TK_AND:
          case TK_OR:
          case TK_SHL:
          case TK_SHR:
          case TK_EQ:
          case TK_NEQ:
          case TK_GT:
          case TK_LT:
          case TK_GE:
          case TK_LE:
            tokens[nr_token].type = rules[i].token_type;
            assert(substr_len == 1 || (rules[i].token_type >= TK_AND && rules[i].token_type <= TK_LE));
            nr_token ++;
            break;

          default: TODO();
        }

        break;
      }
    }

    if (i == NR_REGEX) {
      printf("no match at position %d\n%s\n%*.s^\n", position, e, position, "");
      return false;
    }
  }

  return true;
}

uint32_t expr(char *e, bool *success) {
  if (!make_token(e)) {
    *success = false;
    return 0;
  }

  /* TODO: Insert codes to evaluate the expression. */
  int ptr=0;
  *success = true;
  
  static bool is_factor_end(int pos) {
    if (pos < 0) return false; // 表达式开头
    Token t_prev = tokens[pos];
    // 因子结尾的 Token 类型：数字、寄存器、右括号
    return (t_prev.type == TK_DEC || t_prev.type == TK_HEX || 
            t_prev.type == TK_REG || t_prev.type == ')');
  }


  // 解析运算符
  uint32_t parse_factor() {
    if (ptr >= nr_token || !*success) return 0;
    Token t = tokens[ptr];
    uint32_t val = 0;

    if (t.type == TK_DEC) {
      val = strtoul(t.str, NULL, 10);
      ptr++;
    }
    else if (t.type == TK_HEX) {
      val = strtoul(t.str, NULL, 16);
      ptr++;
    }
    else if (t.type == TK_REG) {
      char reg_name[32];
      strncpy(reg_name, t.str + 1, strlen(t.str) - 1);
      reg_name[strlen(t.str) - 1] = '\0';
      if (!strcmp(reg_name, "eax")) val = cpu.eax;
      else if (!strcmp(reg_name, "ebx")) val = cpu.ebx;
      else if (!strcmp(reg_name, "ecx")) val = cpu.ecx;
      else if (!strcmp(reg_name, "edx")) val = cpu.edx;
      else if (!strcmp(reg_name, "esp")) val = cpu.esp;
      else if (!strcmp(reg_name, "ebp")) val = cpu.ebp;
      else if(!strcmp(reg_name, "esi")) val = cpu.esi;
      else if (!strcmp(reg_name, "edi")) val = cpu.edi;
      else if (!strcmp(reg_name, "eip")) val = cpu.eip;
      else { *success = false; return 0; }
      ptr++;
    }

    else if (t.type == '(') {
      ptr++; 
      val = parse_expr(); 
      if (ptr >= nr_token || tokens[ptr].type != ')') { *success = false; return 0; }
      ptr++; 
    }
    // 解引用（适配 *0x100/*$esp 这类内存表达式，x/p 命令核心）
    else if (t.type == '*'&& !is_factor_end(ptr - 1)) {
      ptr++; // 跳过 '*'
      uint32_t addr = parse_factor(); // 解析内存地址
      // 替换为 NEMU 真实内存读取接口（x 命令核心）
      val = vaddr_read(addr, 4); // 读取 4 字节内存
    }

    else if (t.type == '-') {
      ptr++;
      val = -parse_factor();
    } else if (t.type == '!') {
      ptr++;
      val = !parse_factor();
    }else if (t.type == '~') { // 按位非
      ptr++;
      val = ~parse_factor(); 
    }else {
      *success = false; 
    }
    return val;
  }
  
  // ========== 层级2：乘/除 ==========
  uint32_t parse_term() {
    uint32_t val = parse_factor();
    while (ptr < nr_token && *success) {
      Token t = tokens[ptr];
      if (t.type == '*') {
        ptr++;
        val *= parse_factor();
      } else if (t.type == '/') {
        ptr++;
        uint32_t div = parse_factor();
        if (div == 0) { *success = false; return 0; }
        val /= div;
      } else {
        break;
      }
    }
    return val;
  }

  // ========== 层级3：加/减 ==========
    uint32_t parse_expr_add() {
    uint32_t val = parse_term();
    while (ptr < nr_token && *success) {
      Token t = tokens[ptr];
      if (t.type == '+') {
        ptr++;
        val += parse_term();
      } else if (t.type == '-') {
        ptr++;
        val -= parse_term();
      } else {
        break;
      }
    }
    return val;
  }

  // ========== 层级4：移位（<< >>） ==========
  uint32_t parse_expr_shift() {
    uint32_t val = parse_expr_add();
    while (ptr < nr_token && *success) {
      Token t = tokens[ptr];
      if (t.type == TK_SHL) { // <<
        ptr++;
        val <<= parse_expr_add();
      } else if (t.type == TK_SHR) { // >>
        ptr++;
        val >>= parse_expr_add();
      } else {
        break;
      }
    }
    return val;
  }
  
    // ========== 层级4：移位（<< >>） ==========
  uint32_t parse_expr_shift() {
    uint32_t val = parse_expr_add();
    while (ptr < nr_token && *success) {
      Token t = tokens[ptr];
      if (t.type == TK_SHL) { // <<
        ptr++;
        val <<= parse_expr_add();
      } else if (t.type == TK_SHR) { // >>
        ptr++;
        val >>= parse_expr_add();
      } else {
        break;
      }
    }
    return val;
  }

  // ========== 层级5：比较（> < >= <= == !=） ==========
  uint32_t parse_expr_cmp() {
    uint32_t val = parse_expr_shift();
    while (ptr < nr_token && *success) {
      Token t = tokens[ptr];
      uint32_t rhs = 0;
      switch (t.type) {
        case TK_GT: // >
          ptr++; rhs = parse_expr_shift(); val = (val > rhs) ? 1 : 0; break;
        case TK_LT: // <
          ptr++; rhs = parse_expr_shift(); val = (val < rhs) ? 1 : 0; break;
        case TK_GE: // >=
          ptr++; rhs = parse_expr_shift(); val = (val >= rhs) ? 1 : 0; break;
        case TK_LE: // <=
          ptr++; rhs = parse_expr_shift(); val = (val <= rhs) ? 1 : 0; break;
        case TK_EQ: // ==
          ptr++; rhs = parse_expr_shift(); val = (val == rhs) ? 1 : 0; break;
        case TK_NEQ: // !=
          ptr++; rhs = parse_expr_shift(); val = (val != rhs) ? 1 : 0; break;
        default: return val;
      }
    }
    return val;
  }

  // ========== 层级6：逻辑与（&&） ==========
  uint32_t parse_expr_and() {
    uint32_t val = parse_expr_cmp();
    while (ptr < nr_token && *success && tokens[ptr].type == TK_AND) {
      ptr++;
      val = val && parse_expr_cmp();
    }
    return val;
  }

  // ========== 层级7：逻辑或（||，最低优先级） ==========
  uint32_t parse_expr_or() {
    uint32_t val = parse_expr_and();
    while (ptr < nr_token && *success && tokens[ptr].type == TK_OR) {
      ptr++;
      val = val || parse_expr_and();
    }
    return val;
  }

  uint32_t result = parse_expr_or();

  // 校验：表达式是否完整解析
  if (*success && ptr < nr_token) *success = false;

  // 释放Token内存
  for (int i=0; i<nr_token; i++) {
    if (tokens[i].str) free(tokens[i].str);
    tokens[i].str = NULL;
  }
  nr_token = 0;
  TODO();

  return 0;
}
