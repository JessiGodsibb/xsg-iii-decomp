#include "common.h"
#include "main/xc_decode.h"
#include "main/xgl_jpeg.h"

INCLUDE_ASM("asm/main/nonmatchings/tu389", func_002CF098);

typedef int s32;
void func_001B5F28();
s32 func_001B6520();
s32 func_001B6798(s32 bitstreamBuffer);
void xcBlockClear(void *block);
void *memset();
typedef struct JpegDecodeRequest {
    s32 unk_00;
    s32 decoderSource;
    s32 imageDestination;
    s32 width;
    s32 height;
} JpegDecodeRequest;

void xglJpegDecodeImage(JpegDecodeRequest *jpegRequest) {
    XcLoadCommand jpegDecoder;
    JpegDecodeControl jpeg_params;
    s32 bitstreamBuffer;

    bitstreamBuffer = func_001B6520(jpegRequest->width * jpegRequest->height);
    xcBlockClear(&jpegDecoder);
    jpegDecoder.buffer = (void *) bitstreamBuffer;
    jpegDecoder.key = jpegRequest->decoderSource;
    func_001B70F0(&jpegDecoder);
    func_001B5F28(0, 0, 0);
    memset(&jpeg_params, 0, sizeof(JpegDecodeControl));
    jpeg_params.jpegBytes = (u8 *) bitstreamBuffer;
    jpeg_params.decodedBuffer = (u8 *) jpegRequest->imageDestination;
    xglJpegDecode(&jpeg_params);
    func_001B6798(bitstreamBuffer);
}

INCLUDE_ASM("asm/main/nonmatchings/tu389", func_002CF1A0);

INCLUDE_ASM("asm/main/nonmatchings/tu389", func_002CF448);

INCLUDE_ASM("asm/main/nonmatchings/tu389", func_002CF518);

INCLUDE_ASM("asm/main/nonmatchings/tu389", func_002CF728);

INCLUDE_ASM("asm/main/nonmatchings/tu389", func_002CF8A8);
