/* SPDX-License-Identifier: MPL-2.0 */
/*
 * platform.c - where the Ethernet MAC address of the board comes from.
 *
 * The LAN9514 on a Raspberry Pi 3B has no EEPROM, so its MAC registers read
 * 'ff:ff:ff:ff:ff:ff' until software programs them. The address belongs to
 * the board: the firmware writes it into the device tree, and
 * devicetree.resource is the one place the class takes it from
 * ("local-mac-address" of the node that the /aliases/ethernet0 alias points
 * to). Without it the class does not start: it asks the firmware nothing by
 * itself and invents no address.
 */

#include <exec/types.h>
#include <exec/memory.h>
#include <exec/execbase.h>
#include <proto/exec.h>

#include "psd_api.h"
#include "dt_api.h"
#include "smsc95xx.h"

BOOL plat_mac_valid(const UBYTE *mac)
{
    UBYTE or_all = 0, and_all = 0xFF;
    int i;

    for (i = 0; i < 6; i++) {
        or_all |= mac[i];
        and_all &= mac[i];
    }
    if (or_all == 0 || and_all == 0xFF)
        return FALSE;           /* all zeroes or all ones */
    if (mac[0] & 1)
        return FALSE;           /* multicast bit: not a station address */
    return TRUE;
}

static BOOL mac_from_devicetree(APTR dt, UBYTE *mac)
{
    APTR key, prop;
    CONST_STRPTR path;
    BOOL ok = FALSE;

    if (!(key = DT_OpenKey(dt, "/aliases")))
        return FALSE;
    prop = DT_FindProperty(dt, key, "ethernet0");
    path = prop ? (CONST_STRPTR)DT_GetPropValue(dt, prop) : NULL;
    DT_CloseKey(dt, key);
    if (!path)
        return FALSE;

    if ((key = DT_OpenKey(dt, path))) {
        static const char *const names[] = { "local-mac-address", "mac-address", NULL };
        int n;

        for (n = 0; names[n] && !ok; n++) {
            prop = DT_FindProperty(dt, key, (CONST_STRPTR)names[n]);
            if (prop && DT_GetPropLen(dt, prop) >= 6) {
                const UBYTE *v = (const UBYTE *)DT_GetPropValue(dt, prop);
                int i;

                for (i = 0; i < 6; i++)
                    mac[i] = v[i];
                ok = plat_mac_valid(mac);
            }
        }
        DT_CloseKey(dt, key);
    }
    return ok;
}

/* TRUE with the six bytes of the board's address, FALSE when the device tree
 * has none: the caller then gives up. */
BOOL plat_get_mac(UBYTE *mac)
{
    APTR dt = OpenResource("devicetree.resource");

    return dt != NULL && mac_from_devicetree(dt, mac);
}
