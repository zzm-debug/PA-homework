#include "cpu/exec.h"

make_EHelper(test) {
  //TODO();
  rtl_and(&t2, &id_dest->val, &id_src->val);

  rtl_update_ZFSF(&t2, id_dest->width);

  rtl_set_CF(&tzero);
  rtl_set_OF(&tzero);

  print_asm_template2(test);
}

make_EHelper(and) {
  //TODO();
  rtl_and(&t2, &id_dest->val, &id_src->val);
  operand_write(id_dest, &t2);

  rtl_update_ZFSF(&t2, id_dest->width);
  rtl_set_CF(&tzero);
  rtl_set_OF(&tzero);

  print_asm_template2(and);
}

make_EHelper(xor) {
  //TODO();
  rtl_xor(&t2, &id_dest->val, &id_src->val);

  operand_write(id_dest, &t2);

  rtl_update_ZFSF(&t2, id_dest->width);
  rtl_set_CF(&tzero);
  rtl_set_OF(&tzero);

  print_asm_template2(xor);
}

make_EHelper(or) {
  //TODO();
  rtl_or(&t2, &id_dest->val, &id_src->val);
  operand_write(id_dest, &t2);

  rtl_update_ZFSF(&t2, id_dest->width);
  rtl_set_CF(&tzero);
  rtl_set_OF(&tzero);

  print_asm_template2(or);
}

make_EHelper(sar) {
  //TODO();
  // unnecessary to update CF and OF in NEMU
  rtl_sar(&t2, &id_dest->val, &id_src->val);
  operand_write(id_dest, &t2);
  rtl_update_ZFSF(&t2, id_dest->width);

  print_asm_template2(sar);
}

make_EHelper(shl) {
  //TODO();
  // unnecessary to update CF and OF in NEMU
  rtl_shl(&t2, &id_dest->val, &id_src->val);
  operand_write(id_dest, &t2);
  rtl_update_ZFSF(&t2, id_dest->width);

  print_asm_template2(shl);
}

make_EHelper(shr) {
  //TODO();
  // unnecessary to update CF and OF in NEMU
  rtl_shr(&t2, &id_dest->val, &id_src->val);
  operand_write(id_dest, &t2);
  rtl_update_ZFSF(&t2, id_dest->width);

  print_asm_template2(shr);
}

make_EHelper(setcc) {
  uint8_t subcode = decoding.opcode & 0xf;
  rtl_setcc(&t2, subcode);
  operand_write(id_dest, &t2);

  print_asm("set%s %s", get_cc_name(subcode), id_dest->str);
}

make_EHelper(not) {
  //TODO();
  rtl_mv(&t2,&id_dest->val);
  rtl_not(&t2);
  operand_write(id_dest, &t2);

  rtl_update_ZFSF(&t2, id_dest->width);

  print_asm_template1(not);
}

make_EHelper(rol) {
  uint32_t val = id_dest->val;
  uint32_t count = id_src->val & 0x1f;
  uint32_t width = id_dest->width;
  uint32_t bits = width * 8;

  uint32_t mask;
  if (width == 1) {
    mask = 0xff;
  } else if (width == 2) {
    mask = 0xffff;
  } else {
    mask = 0xffffffff;
  }

  val &= mask;

  if (count != 0) {
    count %= bits;

    uint32_t res;
    if (count == 0) {
      res = val;
    } else {
      res = ((val << count) | (val >> (bits - count))) & mask;
    }

    operand_write(id_dest, &res);

    /*
     * ROL:
     * CF = result 的最低位
     * OF 只有 count == 1 时有定义，OF = MSB(result) XOR CF
     */
    rtlreg_t cf = res & 0x1;
    rtl_set_CF(&cf);

    if ((id_src->val & 0x1f) == 1) {
      rtlreg_t msb = (res >> (bits - 1)) & 0x1;
      rtlreg_t of = msb ^ cf;
      rtl_set_OF(&of);
    }
  }

  print_asm_template2(rol);
}