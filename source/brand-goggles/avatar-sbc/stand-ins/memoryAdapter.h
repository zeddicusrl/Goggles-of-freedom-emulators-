/* Stand-in for Allwinner's video library (closed, not used here), written from how view.c calls it. SPDX: GPL-2.0-only */
#pragma once
struct ScMemOpsS { int x; };
struct ScMemOpsS *MemAdapterGetOpsS(void); int CdcMemOpen(struct ScMemOpsS *); void CdcMemClose(struct ScMemOpsS *); void CdcMemFlushCache(struct ScMemOpsS *, void *, int);
