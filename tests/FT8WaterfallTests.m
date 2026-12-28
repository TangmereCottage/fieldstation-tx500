#import <Cocoa/Cocoa.h>
#import <dispatch/dispatch.h>
#import <math.h>
#import "TX500FT8WaterfallView.h"

static void Check(BOOL condition, NSString *message) {
    if (!condition) {
        fprintf(stderr, "FAIL: %s\n", message.UTF8String);
        exit(1);
    }
}

static void RenderView(TX500FT8WaterfallView *view, NSBitmapImageRep *bitmap) {
    NSGraphicsContext *context = [NSGraphicsContext graphicsContextWithBitmapImageRep:bitmap];
    Check(context != nil, @"bitmap graphics context is available");
    [NSGraphicsContext saveGraphicsState];
    [NSGraphicsContext setCurrentContext:context];
    [view drawRect:view.bounds];
    [context flushGraphics];
    [NSGraphicsContext restoreGraphicsState];
}

int main(void) {
    @autoreleasepool {
        TX500FT8WaterfallView *view = [[TX500FT8WaterfallView alloc] initWithFrame:NSMakeRect(0, 0, 900, 120)];
        Check(view != nil, @"waterfall view initializes");

        NSBitmapImageRep *bitmap = [[NSBitmapImageRep alloc]
            initWithBitmapDataPlanes:NULL
            pixelsWide:900
            pixelsHigh:120
            bitsPerSample:8
            samplesPerPixel:4
            hasAlpha:YES
            isPlanar:NO
            colorSpaceName:NSCalibratedRGBColorSpace
            bytesPerRow:0
            bitsPerPixel:0];
        Check(bitmap != nil, @"waterfall bitmap initializes");

        float *magnitudes = calloc(256, sizeof(float));
        Check(magnitudes != NULL, @"spectrum test buffer allocates");
        for (int i = 0; i < 256; i++) magnitudes[i] = 0.5f + 0.5f * sinf((float)i * 0.1f);

        // Reproduce sustained decode traffic while AppKit draws on the main
        // thread. The writer intentionally runs much faster than display refresh.
        dispatch_group_t writers = dispatch_group_create();
        dispatch_group_async(writers, dispatch_get_global_queue(QOS_CLASS_USER_INITIATED, 0), ^{
            for (int frame = 0; frame < 10000; frame++) {
                magnitudes[frame % 256] = (float)(frame % 100) / 100.0f;
                [view appendSpectrumRow:magnitudes count:256];
            }
        });

        for (int frame = 0; frame < 1000; frame++) {
            view.isTransmitting = ((frame % 17) == 0);
            view.rxFrequencyHz = 200.0f + (float)(frame % 2700);
            view.txFrequencyHz = 2900.0f - (float)(frame % 2700);
            RenderView(view, bitmap);
        }

        Check(dispatch_group_wait(writers, dispatch_time(DISPATCH_TIME_NOW, 10 * NSEC_PER_SEC)) == 0,
              @"concurrent spectrum writer finishes without deadlock");
        [view clearWaterfall];
        view.showCallsignTags = YES;
        view.activeStationTags = @[
            @{@"freq": @(1200.0f), @"call": @"DL7XYZ", @"snr": @(-8), @"isCQ": @(YES)},
            @{@"freq": @(2186.0f), @"call": @"ER3PM", @"snr": @(-14), @"isCQ": @(NO)}
        ];
        RenderView(view, bitmap);
        Check(bitmap.bitmapData != NULL, @"rendered bitmap with callsign tags remains valid");

        // The occupancy strip: empty, with one curve, with both, and with data too short to draw.
        RenderView(view, bitmap);
        float curve[300];
        for (int i = 0; i < 300; i++) curve[i] = 0.04f + 0.3f * (float)((i / 20) % 2);
        view.occupancyEven = [NSData dataWithBytes:curve length:sizeof(curve)];
        view.occupancyThreshold = 0.09f;
        RenderView(view, bitmap);
        view.occupancyOdd = [NSData dataWithBytes:curve length:sizeof(curve) / 2];   // too short: ignored
        RenderView(view, bitmap);
        view.occupancyOdd = [NSData dataWithBytes:curve length:sizeof(curve)];
        view.occupancyEmphasis = 1;
        RenderView(view, bitmap);
        Check(bitmap.bitmapData != NULL, @"rendered bitmap with the occupancy strip remains valid");

        // The places to transmit are marked in the strip, including a malformed one, without harm.
        view.clearGaps = @[@{@"low": @1000, @"high": @1200, @"tx": @1075, @"clear": @YES},
                           @{@"low": @1700, @"high": @1770, @"tx": @1710, @"clear": @NO},
                           @{@"low": @2000, @"high": @1900, @"tx": @1950, @"clear": @YES}];
        RenderView(view, bitmap);
        view.clearGapsDimmed = YES;
        RenderView(view, bitmap);
        Check(bitmap.bitmapData != NULL, @"rendered bitmap with quiet stretches marked remains valid");

        // Pressing on a marker takes hold of that marker. The view is 900 points wide and a
        // box starts at its frequency and is 50 Hz (15 points) wide: 1500 Hz covers x = 450 to
        // 465, 1200 Hz covers 360 to 375. A press counts within 11.5 points of a box's middle.
        view.txFrequencyHz = 1500.0f;
        view.rxFrequencyHz = 1200.0f;
        Check([view pressAtXTakesTransmitMarker:450.0] && [view pressAtXTakesTransmitMarker:459.0] &&
              [view pressAtXTakesTransmitMarker:464.0], @"a press on the red box takes the transmit marker");
        Check(![view pressAtXTakesTransmitMarker:360.0] && ![view pressAtXTakesTransmitMarker:368.0],
              @"a press on the green box takes the receive marker");
        Check(![view pressAtXTakesTransmitMarker:470.0] && ![view pressAtXTakesTransmitMarker:100.0],
              @"a press away from both moves the receive marker, as before");
        view.txFrequencyHz = 1210.0f;   // 363 to 378, overlapping the receive box at 360 to 375
        Check([view pressAtXTakesTransmitMarker:371.0] && ![view pressAtXTakesTransmitMarker:368.0],
              @"where the boxes overlap, the nearer centre wins");
        view.txFrequencyHz = 1200.0f;
        Check(![view pressAtXTakesTransmitMarker:367.0], @"with the boxes exactly together, a press moves the receive marker");
        printf("PASS: a press on the waterfall takes the marker under the pointer\n");

        free(magnitudes);
        printf("PASS: FT8 waterfall survived concurrent ingestion, callsign tags overlay, and 1000 render cycles\n");
    }
    return 0;
}
