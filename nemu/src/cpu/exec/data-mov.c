#include "cpu/exec.h"

make_EHelper(mov) {
  operand_write(id_dest, &id_src->val);
  print_asm_template2(mov);
}

make_EHelper(push) {
  //TODO();
  rtl_sext(&t1, &id_dest->val, id_dest->width);

  printf("PUSH eip=%08x op=%s width=%d val=%08x esp_before=%08x\n",
      decoding.seq_eip, id_dest->str, id_dest->width, t1, cpu.esp);

  rtl_push(&t1);

  printf("PUSH esp_after=%08x\n", cpu.esp);

  print_asm_template1(push);
}

make_EHelper(pop) {
  //TODO();
  rtl_pop(&t1);
  operand_write(id_dest, &t1);

  print_asm_template1(pop);
}

make_EHelper(pusha) {
  //TODO();
  
  print_asm("pusha");
}

make_EHelper(popa) {
  TODO();

  print_asm("popa");
}

make_EHelper(leave) {
  //TODO();
  rtl_lr_l(&t0, R_EBP);
  rtl_sr_l(R_ESP, &t0);
   
  rtl_pop(&t1);
  rtl_sr_l(R_EBP, &t1);

  print_asm("leave");
}

make_EHelper(cltd) {
  if (decoding.is_operand_size_16) {
    //TODO();
    cpu.edx = (cpu.eax & 0x80000000) ? 0xffff : 0;
  }
  else {
    TODO();
  }

  print_asm(decoding.is_operand_size_16 ? "cwtl" : "cltd");
}

make_EHelper(cwtl) {
  if (decoding.is_operand_size_16) {
    TODO();
  }
  else {
    TODO();
  }

  print_asm(decoding.is_operand_size_16 ? "cbtw" : "cwtl");
}

make_EHelper(movsx) {
  id_dest->width = decoding.is_operand_size_16 ? 2 : 4;
  rtl_sext(&t2, &id_src->val, id_src->width);
  operand_write(id_dest, &t2);
  print_asm_template2(movsx);
}

make_EHelper(movzx) {
  id_dest->width = decoding.is_operand_size_16 ? 2 : 4;
  operand_write(id_dest, &id_src->val);
  print_asm_template2(movzx);
}

make_EHelper(lea) {
  rtl_li(&t2, id_src->addr);
  operand_write(id_dest, &t2);
  print_asm_template2(lea);
}
