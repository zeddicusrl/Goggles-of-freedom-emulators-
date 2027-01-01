/* Stand-in for Allwinner's video decoder: every packet counts as one picture, nothing is decoded. SPDX: GPL-2.0-only */
#pragma once
#include "memoryAdapter.h"
#include <stdint.h>
enum { VIDEO_CODEC_FORMAT_H265 = 1, PIXEL_FORMAT_NV12 = 1 };
enum { VDECODE_RESULT_OK = 0, VDECODE_RESULT_FRAME_DECODED, VDECODE_RESULT_NO_FRAME_BUFFER, VDECODE_RESULT_NO_BITSTREAM, VDECODE_RESULT_RESOLUTION_CHANGE };
typedef struct VideoDecoder VideoDecoder;
typedef struct { int eCodecFormat, nWidth, nHeight, nFrameRate, bIsFramePackage; } VideoStreamInfo;
typedef struct { int eOutputPixelFormat, bNoBFrames, bDispErrorFrame, nVbvBufferSize; struct ScMemOpsS *memops; int nDisplayHoldingFrameBufferNum, nDecodeSmoothFrameBufferNum, nAlignStride; } VConfig;
typedef struct { char *pData; int nLength; int64_t nPts; int bIsFirstPart, bIsLastPart, bValid; } VideoStreamDataInfo;
typedef struct { int nWidth, nHeight, nLineStride, nBufFd, bFrameErrorFlag; int64_t nPts; char *pData0, *pData1; } VideoPicture;
VideoDecoder *CreateVideoDecoder(void); void DestroyVideoDecoder(VideoDecoder *);
int InitializeVideoDecoder(VideoDecoder *, VideoStreamInfo *, VConfig *); int ReopenVideoEngine(VideoDecoder *, VConfig *, VideoStreamInfo *);
int RequestVideoStreamBuffer(VideoDecoder *, int, char **, int *, char **, int *, int); int SubmitVideoStreamData(VideoDecoder *, VideoStreamDataInfo *, int);
int DecodeVideoStream(VideoDecoder *, int, int, int, int64_t); VideoPicture *RequestPicture(VideoDecoder *, int); int ReturnPicture(VideoDecoder *, VideoPicture *);
