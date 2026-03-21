#include "nemu.h"

/* We use the POSIX regex functions to process regular expressions.
 * Type 'man regex' for more information about POSIX regex functions.
 */
#include <sys/types.h>
#include <regex.h>

enum {
  TK_NOTYPE = 256, TK_EQ,TK_HEX,TK_DEC,TK_REG, TK_AND, TK_OR, TK_SHL, TK_SHR,
  TK_NEQ, TK_GT, TK_LT, TK_GE, TK_LE,DEREF,UNMINUS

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
  {"<<", TK_SHL},        // shift left
  {">>", TK_SHR},         // shift right
  {"!=", TK_NEQ},        // not equal
  {">=", TK_GE},         // greater than or equal
  {"<=", TK_LE},          // less than or equal
  {">", TK_GT},          // greater than
  {"<", TK_LT},           // less than
  {"\\!", '!'},          // not
  {"&&", TK_AND},        // and
  {"\\|\\|", TK_OR},      // or
  {"\\&", '&'},          // bitwise and
  {"\\|", '|'},          // bitwise or
  {"\\^", '^'},          // bitwise xor
  {"\\~", '~'},          // bitwise not
  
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
    ret = regcomp(&re[i], rules[i].regex, REG_EXTENDED);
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


 rtlreg_t isa_reg_str2val(const char *s)
  {
  if (strcmp(s, "eax") == 0) return cpu.eax;
  else if (strcmp(s, "ecx") == 0) return cpu.ecx;
  else if (strcmp(s, "edx") == 0) return cpu.edx;
  else if (strcmp(s, "ebx") == 0) return cpu.ebx;
  else if (strcmp(s, "esp") == 0) return cpu.esp;
  else if (strcmp(s, "ebp") == 0) return cpu.ebp;
  else if (strcmp(s, "esi") == 0) return cpu.esi;
  else if (strcmp(s, "edi") == 0) return cpu.edi;
  else if (strcmp(s, "eip") == 0) return cpu.eip;
  else Assert(0,"Unknown register: %s", s);
  }

  bool check_parentheses(int p, int q) {
    if (tokens[p].type != '(' || tokens[q].type != ')') return false;
    int count = 0;
    for (int i = p + 1; i < q; i++) {
      if (tokens[i].type == '(') count++;
      else if (tokens[i].type == ')') {
        if (count == 0) return false;
        count--;
      }
    }
    return count == 0;
  }

  int find_main_op(int p, int q) {
    int op = -1;
    int min_precedence = 100; // Initialize with a large value
    int parentheses_count = 0;

    for (int i = p; i <= q; i++) {
      if (tokens[i].type == '(') {
        parentheses_count++;
      } else if (tokens[i].type == ')') {
        parentheses_count--;
      } else if (parentheses_count == 0) { // Only consider operators outside parentheses
        int precedence = 0;
        bool is_Unary_operator=false;
        switch (tokens[i].type) {
          case '!':
          case '~':
          case UNMINUS:
          case DEREF:
            precedence = 1;
            is_Unary_operator=true;
            break;
          case '*':
          case '/':
            precedence = 2; // Multiplication operator
            break;
          case '+':
          case '-':
            precedence = 3; // Addition operator
            break;
          case TK_SHL:
          case TK_SHR:
            precedence = 4; // Shift operators
            break;
          case TK_GT:
          case TK_LT:
          case TK_GE:
          case TK_LE:
            precedence = 5; // Relational operators
            break;
          case TK_EQ:
          case TK_NEQ:
            precedence = 6; // Equality operators
            break;
          case '&':
            precedence = 7; // Bitwise AND operator
            break;
          case '^':
            precedence = 8; // Bitwise XOR operator
            break;
          case '|':
            precedence = 9; // Bitwise OR operator
            break;
          case TK_AND:
            precedence = 10; // Logical AND operator
            break;
          case TK_OR:
            precedence = 11; // Logical OR operator
            break;
          default: continue; // Skip non-operator tokens
        }
        if ((!is_Unary_operator&&precedence < min_precedence)||(is_Unary_operator&&precedence <= min_precedence)) {
          min_precedence = precedence;
          op = i;
        }
      }
    }
    return op;
  }

uint32_t eval(int p, int q,bool *success) {
    if (p > q) {
        *success = false;
        return 0;
    }
    else if (p == q) {
        uint32_t val = 0;
        switch (tokens[p].type) {
            case TK_HEX: sscanf(tokens[p].str, "%x", &val); break;
            case TK_DEC: sscanf(tokens[p].str, "%d", &val); break;
            case TK_REG: val = isa_reg_str2val(tokens[p].str); break;
            default: assert(0);
        }
        return val;
    }
    else if (check_parentheses(p, q) == true) {
        return eval(p + 1, q - 1,success);
    }
    else {
        int op = find_main_op(p, q);
        if (op == -1) {
            *success = false;
            return 0;
        }

        switch (tokens[op].type) {
            case UNMINUS:
                return -eval(op + 1, q, success);
            case DEREF:
                return vaddr_read(eval(op + 1, q,success), 4);
            case '!':
                return !eval(op + 1, q, success);
            case '~':
                return ~eval(op + 1, q, success);
            default: {
                uint32_t val1 = eval(p, op - 1,success);
                uint32_t val2 = eval(op + 1, q,success);
                switch (tokens[op].type) {
                    case '+': return val1 + val2;
                    case '-': return val1 - val2;
                    case '*': return val1 * val2;
                    case '/': 
                        if (val2 == 0) { *success = false; return 0; }
                        return val1 / val2;
                    case TK_AND: return val1 && val2;
                    case TK_OR: return val1 || val2;
                    case TK_SHL: return val1 << val2;
                    case TK_SHR: return val1 >> val2;
                    case TK_EQ: return val1 == val2;
                    case TK_NEQ: return val1 != val2;
                    case TK_GT: return val1 > val2;
                    case TK_LT: return val1 < val2;
                    case TK_GE: return val1 >= val2;
                    case TK_LE: return val1 <= val2;
                    case '&': return val1 & val2;
                    case '^': return val1 ^ val2;
                    case '|': return val1 | val2;
                    default: assert(0);
                }
            }
        }
    }
}

uint32_t expr(char *e, bool *success) {
  if (!make_token(e)) {
    *success = false;
    return 0;
  }

  /* TODO: Insert codes to evaluate the expression. */
  *success = true;
  
  for (int i = 0; i < nr_token; i++) {
    if (tokens[i].type == '-' && (i == 0 || (tokens[i-1].type != TK_DEC && tokens[i-1].type != TK_HEX && tokens[i-1].type != TK_REG && tokens[i-1].type != ')'))) {
      tokens[i].type = UNMINUS; // Mark as unary minus
    }
    else if (tokens[i].type == '*' && (i == 0 || (tokens[i-1].type != TK_DEC && tokens[i-1].type != TK_HEX && tokens[i-1].type != TK_REG && tokens[i-1].type != ')'))) {
      tokens[i].type = DEREF; // Mark as dereference operator
    }
  }

  uint32_t result = eval(0, nr_token - 1, success);

  nr_token = 0;
  return result;
}
