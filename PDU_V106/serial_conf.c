/*
 * Copyright 2003, ZiLOG Inc.
 * All Rights Reserved
 *
 * This is UNPUBLISHED PROPRIETARY SOURCE CODE of ZiLOG Inc., and might
 * contain proprietary, confidential and trade secret information of
 * ZiLOG, our partners and parties from which this code has been licensed.
 *
 * The contents of this file may not be disclosed to third parties, copied or
 * duplicated in any form, in whole or in part, without the prior written
 * permission of ZiLOG Inc.
 */
 /*
 * Copyright 2001, Metro Link, Inc.
 * All Rights Reserved
 *
 * This is UNPUBLISHED PROPRIETARY SOURCE CODE of Metro Link, Inc. and may
 * contain proprietary, confidential and trade secret information of
 * Metro Link, Inc. and/or its partners.
 *
 * The contents of this file may not be disclosed to third parties, copied or
 * duplicated in any form, in whole or in part, without the prior written
 * permission of Metro Link, Inc.
 *
 */

#include <kernel.h>

struct serialparam serparams[2] = {
//  {115200, 8, 1, PARNONE, SERSET_IGNHUP },
//  {115200, 8, 1, PARNONE, SERSET_RTSCTS | SERSET_DTR_ON}
//  Modified  4/02/05 for HUB usage: No RX Flow Control
    {57600, 8, 1, PARNONE, SERSET_IGNHUP },
    {57600, 8, 2, PARNONE, SERSET_DTR_ON |SERSET_IGNHUP}
};

