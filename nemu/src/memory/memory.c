#include "nemu.h"
#include "device/mmio.h"

#define PMEM_SIZE (128 * 1024 * 1024)

#define pmem_rw(addr, type) *(type *)({\
    Assert(addr < PMEM_SIZE, "physical address(0x%08x) is out of bound", addr); \
    guest_to_host(addr); \
    })

uint8_t pmem[PMEM_SIZE];

/* Memory accessing interfaces */

uint32_t paddr_read(paddr_t addr, int len) {
  int i=is_mmio(addr);
  if(i!=-1) return mmio_read(addr,len,i);

  if (addr + len >= PMEM_SIZE) {
    printf("BAD paddr_read: addr=%08x len=%d eip=%08x esp=%08x ebp=%08x eax=%08x ecx=%08x edx=%08x ebx=%08x esi=%08x edi=%08x\n",
        addr, len, cpu.eip, cpu.esp, cpu.ebp, cpu.eax, cpu.ecx, cpu.edx, cpu.ebx, cpu.esi, cpu.edi);
  }
  return pmem_rw(addr, uint32_t) & (~0u >> ((4 - len) << 3));
}

void paddr_write(paddr_t addr, int len, uint32_t data) {
  int i=is_mmio(addr);
  if(i!=-1) {
    mmio_write(addr,len,data,i);
    return;
  }
  memcpy(guest_to_host(addr), &data, len);
}

uint32_t vaddr_read(vaddr_t addr, int len) {
  return paddr_read(addr, len);
}

void vaddr_write(vaddr_t addr, int len, uint32_t data) {
  paddr_write(addr, len, data);
}
