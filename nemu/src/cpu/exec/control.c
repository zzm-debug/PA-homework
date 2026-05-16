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
  rtl_li(&t1, decoding.seq_eip);
  rtl_push(&t1);

  decoding.is_jmp = 1;

  print_asm("call %x", decoding.jmp_eip);
}

make_EHelper(ret) {
  //TODO();
  printf("RET before: eip=%08x esp=%08x ebp=%08x eax=%08x ecx=%08x edx=%08x ebx=%08x\n",
      decoding.seq_eip, cpu.esp, cpu.ebp, cpu.eax, cpu.ecx, cpu.edx, cpu.ebx);

  rtl_pop(&decoding.jmp_eip);

  printf("RET after : target=%08x esp=%08x\n",
      decoding.jmp_eip, cpu.esp);

  decoding.is_jmp = 1;

  print_asm("ret");
}

make_EHelper(call_rm) {
  TODO();

  print_asm("call *%s", id_dest->str);
}
