/* SPDX-License-Identifier: MPL-2.0 */
/*
 * romable.h - what the ROM build of the class (SMSC_ROM) uses in place of
 * three global library bases. A ROM is read only, so the module may have no
 * writable section:
 * - SysBase is the long word at address 4 (the linker gets _SysBase=4);
 * - utility.library was only used to walk tag lists: done here;
 * - dos.library was only used to read ENV: settings for measurements: the
 *   ROM build has none, and it starts before dos.library exists.
 * Include it after <proto/utility.h> and <proto/dos.h>.
 */
#ifndef SMSC95XX_ROMABLE_H
#define SMSC95XX_ROMABLE_H

#ifdef SMSC_ROM
#include <utility/tagitem.h>

static inline struct TagItem *smsc_find_tag(ULONG tag, const struct TagItem *ti)
{
    if (!ti)
        return NULL;
    for (;;) {
        switch (ti->ti_Tag) {
        case TAG_DONE:
            return NULL;
        case TAG_MORE:
            ti = (const struct TagItem *)ti->ti_Data;
            if (!ti)
                return NULL;
            continue;
        case TAG_SKIP:
            ti += ti->ti_Data;
            break;
        case TAG_IGNORE:
            break;
        default:
            if (ti->ti_Tag == tag)
                return (struct TagItem *)ti;
            break;
        }
        ti++;
    }
}

static inline ULONG smsc_tag_data(ULONG tag, ULONG def, const struct TagItem *ti)
{
    struct TagItem *t = smsc_find_tag(tag, ti);

    return t ? t->ti_Data : def;
}

#undef FindTagItem
#undef GetTagData
#define FindTagItem(tag, tags)      smsc_find_tag((tag), (tags))
#define GetTagData(tag, def, tags)  smsc_tag_data((tag), (def), (tags))

/* No ENV: setting is ever set for the ROM build. */
#undef GetVar
#define GetVar(name, buf, size, flags)  ((void)(name), (void)(buf), (void)(size), -1L)
#endif

#endif /* SMSC95XX_ROMABLE_H */
