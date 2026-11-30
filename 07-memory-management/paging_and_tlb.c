// Paging: a logical address is split into a page number and an offset.
// The page table maps each page to a physical frame, and a small TLB
// (translation look-aside buffer) caches recent translations so most lookups
// skip the page table in memory.
//   page     = address >> 12          (4 KB pages: the low 12 bits are the offset)
//   offset   = address & 0xFFF
//   physical = (frame << 12) | offset
#include <stdbool.h>
#include <stdio.h>

#define OFFSET_BITS 12
#define PAGE_SIZE (1u << OFFSET_BITS)
#define PAGES 16
#define TLB_SIZE 4

// -1 = page not in memory (accessing it causes a page fault)
static const int pageTable[PAGES] = {5, 9, 2, -1, 7, 11, -1, 0, 3, -1, 14, 6, -1, 1, 8, 4};

typedef struct {
    int page, frame;
    bool valid;
} TlbEntry;

static TlbEntry tlb[TLB_SIZE];
static int tlbNext = 0;  // FIFO replacement inside the TLB

static int tlbLookup(int page) {
    for (int i = 0; i < TLB_SIZE; i++)
        if (tlb[i].valid && tlb[i].page == page) return tlb[i].frame;
    return -1;
}

static void tlbInsert(int page, int frame) {
    tlb[tlbNext] = (TlbEntry){page, frame, true};
    tlbNext = (tlbNext + 1) % TLB_SIZE;
}

int main(void) {
    const unsigned addresses[] = {0x1A2B, 0x1F00, 0x2FFF, 0x0004, 0x1A2C, 0x4100,
                                  0x3123, 0x7ABC, 0x2010, 0xB7C5, 0x0FFF, 0x12345};
    const int count = (int)(sizeof addresses / sizeof addresses[0]);
    int hits = 0, misses = 0, faults = 0;

    printf("Page size %u bytes, %d pages, TLB with %d entries\n\n", PAGE_SIZE, PAGES, TLB_SIZE);
    printf("  Logical   Page  Offset  Lookup                Physical\n");
    for (int i = 0; i < count; i++) {
        unsigned addr = addresses[i];
        unsigned page = addr >> OFFSET_BITS;
        unsigned offset = addr & (PAGE_SIZE - 1);
        printf("  0x%05X  %4u   0x%03X  ", addr, page, offset);

        if (page >= PAGES) {
            printf("outside address space -> segmentation fault\n");
            continue;
        }
        int frame = tlbLookup((int)page);
        if (frame != -1) {
            hits++;
            printf("TLB hit               ");
        } else if (pageTable[page] == -1) {
            faults++;
            printf("PAGE FAULT (on disk)  -\n");
            continue;
        } else {
            misses++;
            frame = pageTable[page];
            tlbInsert((int)page, frame);
            printf("TLB miss, page table  ");
        }
        printf("0x%05X (frame %d)\n", ((unsigned)frame << OFFSET_BITS) | offset, frame);
    }

    int translated = hits + misses;
    double hitRatio = translated ? (double)hits / translated : 0;
    printf("\nTLB hits %d, misses %d, page faults %d, hit ratio %.0f%%\n", hits, misses, faults, hitRatio * 100);

    // Effective access time: a TLB hit costs 1 memory access, a miss costs 2 (page table + data)
    const double tlbTime = 10, memTime = 100;  // ns
    double eat = hitRatio * (tlbTime + memTime) + (1 - hitRatio) * (tlbTime + 2 * memTime);
    printf("Effective access time = %.0f%% x %.0f ns + %.0f%% x %.0f ns = %.1f ns\n", hitRatio * 100,
           tlbTime + memTime, (1 - hitRatio) * 100, tlbTime + 2 * memTime, eat);
    return 0;
}
