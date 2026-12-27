/*
 * Advanced De-Esser - Open-source de-esser plugin
 * Copyright (C) 2026 Advanced De-Esser contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include <pfs_core/pfs_core.h>

// Lock-free MIDI CC learn, shared by the Advanced plugins (pfs-core).
using MIDILearnManager = pfs::MIDILearnManager;
