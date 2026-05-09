#include <linux/kernel.h>
#include <linux/syscalls.h>
#include <linux/sched.h>
#include <linux/mm.h>
#include <asm/pgtable.h>
#include <asm/page.h>

SYSCALL_DEFINE2(vtop, pid_t, pid, unsigned long, virtual_address) {
    struct task_struct *task;
    struct mm_struct *mm;
    pgd_t *pgd;
    p4d_t *p4d;
    pud_t *pud;
    pmd_t *pmd;
    pte_t *pte;
    unsigned long physical_address = 0;

    task = find_get_task_by_vpid(pid);
    if (!task)
        return -ESRCH; // Process not found

    mm = get_task_mm(task);
    if (!mm) {
        put_task_struct(task);
        return -EINVAL; // Process has no memory (Kernel or Zombie)
    }

    // Block memory while go through table
    mmap_read_lock(mm);

    // Page Global Directory
    pgd = pgd_offset(mm, virtual_address);
    if (pgd_none(*pgd) || pgd_bad(*pgd))
        goto out;

    // Page 4-Level Directory
    p4d = p4d_offset(pgd, virtual_address);
    if (p4d_none(*p4d) || p4d_bad(*p4d))
        goto out;

    // Page Upper Directory
    pud = pud_offset(p4d, virtual_address);
    if (pud_none(*pud) || pud_bad(*pud))
        goto out;

    // Page Middle Directory
    pmd = pmd_offset(pud, virtual_address);
    if (pmd_none(*pmd) || pmd_bad(*pmd))
        goto out;

    // Page Table Entry
    pte = pte_offset_map(pmd, virtual_address);
    if (!pte)
        goto out;

    // Check if Page in RAM, not in SWAP */
    if (pte_present(*pte)) {
        struct page *page = pte_page(*pte);
        if (page) {
            physical_address = page_to_phys(page) | (virtual_address & ~PAGE_MASK);
        }
    }
    
    pte_unmap(pte);

out:
    mmap_read_unlock(mm);
    mmput(mm);
    put_task_struct(task);

    if (physical_address == 0)
        return -EFAULT;

    return physical_address;
}
