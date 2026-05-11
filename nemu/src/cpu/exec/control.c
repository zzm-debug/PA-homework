#include "cpu/exec.h"

make_EHelper(jmp) {
  // the target address is calculated at the decode stage
  decoding.is_jmp = 1;

  print_asm("jmp %x", decoding.jmp_eip);
}

make_EHelper(jcc) {
  // the target address is calculated at the decode stage
  uint8_t subcode = decoding.opcode & 0xf;
  rtl_setcc(&t2, subcode);
  decoding.is_jmp = t2;

  print_asm("j%s %x", get_cc_name(subcode), decoding.jmp_eip);
}

make_EHelper(jmp_rm) {
  decoding.jmp_eip = id_dest->val;
  decoding.is_jmp = 1;

  print_asm("jmp *%s", id_dest->str);
}

make_EHelper(call) {
  // the target address is calculated at the decode stage
  //TODO();
  rtl_push(&decoding.seq_eip);
  decoding.is_jmp = 1;
  printf("CALL: seq_eip=%08x jmp_eip=%08x esp=%08x\n",
    decoding.seq_eip, decoding.jmp_eip, cpu.esp);

  print_asm("call %x", decoding.jmp_eip);
}

make_EHelper(ret) {
  //TODO();
  printf("RET before: esp=%08x\n", cpu.esp);
  rtl_pop(&decoding.jmp_eip);
  printf("RET after: jmp_eip=%08x esp=%08x\n",
  decoding.jmp_eip, cpu.esp);
  decoding.is_jmp = 1;

  print_asm("ret");
}

make_EHelper(call_rm) {
  TODO();

  print_asm("call *%s", id_dest->str);
}
