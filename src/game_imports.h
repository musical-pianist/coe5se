#pragma once
#ifdef __APPLE__
#include <dlfcn.h>
#include <mach-o/loader.h>
#include <mach-o/nlist.h>
#include <sys/mman.h>
#include <unistd.h>
#endif

static int writeImportSlot(void **slot, void *to, void **previous) {
#ifdef __APPLE__
    size_t page = (size_t)getpagesize();
    void *start = (void *)((uintptr_t)slot & ~(uintptr_t)(page - 1));
    if (mprotect(start, page, PROT_READ | PROT_WRITE)) return 0;
#else
    DWORD old;
    if (!VirtualProtect(slot, sizeof *slot, PAGE_READWRITE, &old)) return 0;
#endif
    *previous = *slot;
    *slot = to;
#ifndef __APPLE__
    VirtualProtect(slot, sizeof *slot, old, &old);
#endif
    return 1;
}

#ifdef __APPLE__
static int isInStubHelper(const unsigned char *image, const void *at) {
    const struct mach_header_64 *header = (const struct mach_header_64 *)image;
    const struct load_command *lc = (const struct load_command *)(header + 1);
    uint64_t base = 0;
    for (uint32_t i = 0; i < header->ncmds; i++, lc = (const void *)((const char *)lc + lc->cmdsize)) {
        if (lc->cmd != LC_SEGMENT_64) continue;
        const struct segment_command_64 *seg = (const void *)lc;
        if (!strncmp(seg->segname, "__TEXT", sizeof seg->segname)) base = seg->vmaddr;
        const struct section_64 *sect = (const void *)(seg + 1);
        for (uint32_t s = 0; s < seg->nsects; s++, sect++)
            if (!strncmp(sect->sectname, "__stub_helper", sizeof sect->sectname))
                return (const unsigned char *)at >= image + (sect->addr - base) && (const unsigned char *)at < image + (sect->addr - base) + sect->size;
    }
    return 0;
}
#endif

static int pointGameImport(const unsigned char *image, const char *symbol, void *to, void **previous) {
    int found = 0;
    void *old = NULL;
#ifdef __APPLE__
    const struct mach_header_64 *header = (const struct mach_header_64 *)image;
    const struct load_command *lc = (const struct load_command *)(header + 1);
    const struct symtab_command *symtab = NULL;
    const struct dysymtab_command *dysymtab = NULL;
    const struct segment_command_64 *linkedit = NULL, *text = NULL;
    for (uint32_t i = 0; i < header->ncmds; i++, lc = (const void *)((const char *)lc + lc->cmdsize)) {
        if (lc->cmd == LC_SYMTAB) symtab = (const void *)lc;
        if (lc->cmd == LC_DYSYMTAB) dysymtab = (const void *)lc;
        if (lc->cmd != LC_SEGMENT_64) continue;
        const struct segment_command_64 *seg = (const void *)lc;
        if (!strncmp(seg->segname, "__LINKEDIT", sizeof seg->segname)) linkedit = seg;
        if (!strncmp(seg->segname, "__TEXT", sizeof seg->segname)) text = seg;
    }
    if (!symtab || !dysymtab || !linkedit || !text) return 0;
    const unsigned char *slide = image - text->vmaddr, *link = slide + linkedit->vmaddr - linkedit->fileoff;
    const struct nlist_64 *symbols = (const void *)(link + symtab->symoff);
    const char *names = (const char *)(link + symtab->stroff);
    const uint32_t *indirect = (const void *)(link + dysymtab->indirectsymoff);
    lc = (const struct load_command *)(header + 1);
    for (uint32_t i = 0; i < header->ncmds; i++, lc = (const void *)((const char *)lc + lc->cmdsize)) {
        if (lc->cmd != LC_SEGMENT_64) continue;
        const struct segment_command_64 *seg = (const void *)lc;
        const struct section_64 *sect = (const void *)(seg + 1);
        for (uint32_t s = 0; s < seg->nsects; s++, sect++) {
            uint32_t type = sect->flags & SECTION_TYPE;
            if (type != S_LAZY_SYMBOL_POINTERS && type != S_NON_LAZY_SYMBOL_POINTERS) continue;
            void **slots = (void **)(uintptr_t)(slide + sect->addr);
            for (uint64_t k = 0; k < sect->size / sizeof(void *) && sect->reserved1 + k < dysymtab->nindirectsyms; k++) {
                uint32_t index = indirect[sect->reserved1 + k];
                if (index & (INDIRECT_SYMBOL_LOCAL | INDIRECT_SYMBOL_ABS) || index >= symtab->nsyms) continue;
                const char *name = names + symbols[index].n_un.n_strx;
                if (name[0] != '_' || strcmp(name + 1, symbol)) continue;
                void *bound = to && isInStubHelper(image, slots[k]) ? dlsym(RTLD_DEFAULT, symbol) : NULL;
                if (to && !bound && isInStubHelper(image, slots[k])) continue;
                if (to && !writeImportSlot(&slots[k], to, found ? &old : previous)) continue;
                if (bound && !found) *previous = bound;
                found++;
            }
        }
    }
#else
    const IMAGE_NT_HEADERS64 *nt = (const IMAGE_NT_HEADERS64 *)(image + ((const IMAGE_DOS_HEADER *)image)->e_lfanew);
    DWORD at = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress;
    for (const IMAGE_IMPORT_DESCRIPTOR *d = (const void *)(image + at); at && d->Name; d++) {
        if (!d->OriginalFirstThunk) continue;
        const IMAGE_THUNK_DATA64 *name = (const void *)(image + d->OriginalFirstThunk);
        void **slot = (void **)(uintptr_t)(image + d->FirstThunk);
        for (; name->u1.AddressOfData; name++, slot++) {
            if (IMAGE_SNAP_BY_ORDINAL64(name->u1.Ordinal)) continue;
            if (strcmp((const char *)((const IMAGE_IMPORT_BY_NAME *)(const void *)(image + name->u1.AddressOfData))->Name, symbol)) continue;
            if (to && !writeImportSlot(slot, to, found ? &old : previous)) continue;
            found++;
        }
    }
#endif
    return found;
}

static int isStringInData(const unsigned char *data, size_t size, const char *word) {
    size_t length = strlen(word) + 1;
    if (size < length) return 0;
    for (const unsigned char *p = data, *last = data + size - length; p <= last; p++) {
        p = memchr(p, word[0], (size_t)(last - p) + 1);
        if (!p) return 0;
        if (!memcmp(p, word, length) && (p == data || !p[-1])) return 1;
    }
    return 0;
}

static int isGameImageString(const unsigned char *image, const char *word) {
#ifdef __APPLE__
    const struct mach_header_64 *header = (const struct mach_header_64 *)image;
    const struct load_command *lc = (const struct load_command *)(header + 1);
    uint64_t base = 0;
    for (uint32_t i = 0; i < header->ncmds; i++, lc = (const void *)((const char *)lc + lc->cmdsize)) {
        if (lc->cmd != LC_SEGMENT_64) continue;
        const struct segment_command_64 *seg = (const void *)lc;
        if (!strncmp(seg->segname, "__TEXT", sizeof seg->segname)) base = seg->vmaddr;
        const struct section_64 *sect = (const void *)(seg + 1);
        for (uint32_t s = 0; s < seg->nsects; s++, sect++) {
            if (!sect->offset || (sect->flags & SECTION_TYPE) == S_ZEROFILL || !strncmp(sect->sectname, "__text", sizeof sect->sectname)) continue;
            if (isStringInData(image + (sect->addr - base), (size_t)sect->size, word)) return 1;
        }
    }
#else
    const IMAGE_NT_HEADERS64 *nt = (const IMAGE_NT_HEADERS64 *)(image + ((const IMAGE_DOS_HEADER *)image)->e_lfanew);
    const IMAGE_SECTION_HEADER *sect = IMAGE_FIRST_SECTION(nt);
    for (int s = 0; s < nt->FileHeader.NumberOfSections; s++, sect++) {
        if (!strncmp((const char *)sect->Name, ".text", sizeof sect->Name)) continue;
        size_t size = sect->SizeOfRawData < sect->Misc.VirtualSize ? sect->SizeOfRawData : sect->Misc.VirtualSize;
        if (isStringInData(image + sect->VirtualAddress, size, word)) return 1;
    }
#endif
    return 0;
}
