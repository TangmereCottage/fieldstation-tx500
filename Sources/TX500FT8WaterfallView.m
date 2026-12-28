//
//  TX500FT8WaterfallView.m
//  Lab599 Utility
//
//  High-Performance 2D Spectrogram & Scrolling Waterfall View for FT8
//

#import "TX500FT8WaterfallView.h"
#import <stdatomic.h>

#define WF_WIDTH 4096
#define WF_HEIGHT 300
#define RULER_HEIGHT 20.0
// The strip under the ruler that shows how occupied each kind of slot has been.
#define OCCUPANCY_HEIGHT 50.0
// An FT8 signal is eight tones 6.25 Hz apart. Its frequency, as the decoder reports it and
// as the transmit setting means it, is that of the LOWEST tone: the signal lies from there
// to 50 Hz above. A marker therefore starts at its frequency and extends to the right.
#define MARKER_WIDTH_HZ 50.0

@interface TX500FT8WaterfallView () {
    BOOL _dragMovesTransmit;   // decided when the mouse goes down, kept for the whole drag
    float _dragGripHz;         // how far into the box the pointer is holding it
    uint32_t *_pixelBuffer;
    NSLock *_bufferLock;
    atomic_bool _displayInvalidationPending;
    float _currentTransmitToneHz;
    NSDictionary<NSAttributedStringKey, id> *_rulerTextAttributes;
    NSDictionary<NSAttributedStringKey, id> *_rxTextAttributes;
    NSDictionary<NSAttributedStringKey, id> *_txTextAttributes;
    NSDictionary<NSAttributedStringKey, id> *_markerTextAttributes;
}
@end

static NSDictionary<NSAttributedStringKey, id> *TX500WaterfallTextAttributes(CGFloat size,
                                                                             NSFontWeight weight,
                                                                             NSColor *preferredColor) {
    // AppKit's font/color factories are nullable at runtime (for example while
    // font services are being rebuilt or the process is under memory pressure).
    // Dictionary literals abort when any object is nil, so build the attributes
    // defensively and keep a usable fallback at every step.
    NSMutableDictionary<NSAttributedStringKey, id> *attributes = [NSMutableDictionary dictionaryWithCapacity:2];

    NSFont *font = [NSFont monospacedSystemFontOfSize:size weight:weight];
    if (!font) font = [NSFont userFixedPitchFontOfSize:size];
    if (!font) font = [NSFont systemFontOfSize:size];
    if (font && NSFontAttributeName) {
        [attributes setObject:font forKey:NSFontAttributeName];
    }

    NSColor *color = preferredColor ?: [NSColor textColor] ?: [NSColor blackColor];
    if (color && NSForegroundColorAttributeName) {
        [attributes setObject:color forKey:NSForegroundColorAttributeName];
    }
    return [attributes copy];
}

@implementation TX500FT8WaterfallView

- (instancetype)initWithFrame:(NSRect)frameRect {
    self = [super initWithFrame:frameRect];
    if (self) {
        _rxFrequencyHz = 1200.0f;
        _txFrequencyHz = 1500.0f;
        _occupancyEmphasis = -1;
        self.toolTip = @"Drag the red box to choose where you transmit, the green box to choose the station you follow. "
                       @"Clicking elsewhere moves the green box; right-click or Shift-click moves the red one.";
        _palette = TX500FT8PaletteRainbow;
        _gain = 1.0f;
        _contrastFloor = 0.0f;
        _scrollSpeed = 1;
        _showCallsignTags = YES;
        _activeStationTags = @[];
        _pixelBuffer = (uint32_t *)calloc(WF_WIDTH * WF_HEIGHT, sizeof(uint32_t));
        _bufferLock = [[NSLock alloc] init];
        atomic_init(&_displayInvalidationPending, false);
        _rulerTextAttributes = TX500WaterfallTextAttributes(9.0, NSFontWeightSemibold, [NSColor labelColor]);
        _rxTextAttributes = TX500WaterfallTextAttributes(8.5, NSFontWeightBold,
            [NSColor colorWithCalibratedRed:0.05 green:0.55 blue:0.22 alpha:1.0]);
        _txTextAttributes = TX500WaterfallTextAttributes(8.5, NSFontWeightBold,
            [NSColor colorWithCalibratedRed:0.90 green:0.15 blue:0.15 alpha:1.0]);

        _markerTextAttributes = TX500WaterfallTextAttributes(9.5, NSFontWeightBold, [NSColor whiteColor]);

        self.wantsLayer = YES;
        self.layer.cornerRadius = 4.0;
        self.layer.masksToBounds = YES;
        self.layer.backgroundColor = [[NSColor colorWithCalibratedWhite:0.95 alpha:1.0] CGColor];
    }
    return self;
}

- (void)dealloc {
    if (_pixelBuffer) {
        free(_pixelBuffer);
        _pixelBuffer = NULL;
    }
}

- (void)clearWaterfall {
    [_bufferLock lock];
    if (_pixelBuffer) {
        memset(_pixelBuffer, 0, WF_WIDTH * WF_HEIGHT * sizeof(uint32_t));
    }
    [_bufferLock unlock];
    [self requestDisplayRefresh];
}

- (void)requestDisplayRefresh {
    if ([NSThread isMainThread]) {
        atomic_store_explicit(&_displayInvalidationPending, false, memory_order_release);
        self.needsDisplay = YES;
        return;
    }

    // Audio callbacks may arrive faster than AppKit can draw. Keep at most one
    // main-queue invalidation pending so decoding cannot grow the dispatch queue.
    if (atomic_exchange_explicit(&_displayInvalidationPending, true, memory_order_acq_rel)) return;
    __weak typeof(self) weakSelf = self;
    dispatch_async(dispatch_get_main_queue(), ^{
        TX500FT8WaterfallView *strongSelf = weakSelf;
        if (!strongSelf) return;
        atomic_store_explicit(&strongSelf->_displayInvalidationPending, false, memory_order_release);
        strongSelf.needsDisplay = YES;
    });
}

+ (NSArray<NSString *> *)paletteNames {
    return @[
        @"Rainbow (SDR)",
        @"Heat (Thermal)",
        @"DigiPan (Classic)",
        @"Lab599 Signature",
        @"Oceanic Blue",
        @"Phosphor Green",
        @"Plasma"
    ];
}

#pragma mark - Spectrum Ingestion & Palette Mapping

static inline uint32_t ColorForMagnitude(float mag, TX500FT8Palette pal) {
    float m = fminf(1.0f, fmaxf(0.0f, mag));
    uint8_t r = 0, g = 0, b = 0;

    switch (pal) {
        case TX500FT8PaletteRainbow: // SDR Rainbow Heatmap: Deep Dark Navy -> Blue -> Cyan -> Green -> Yellow -> Orange -> Red -> White
            if (m < 0.08f) {
                float t = m / 0.08f;
                r = (uint8_t)(t * 2); g = (uint8_t)(4 + t * 8); b = (uint8_t)(16 + t * 24);
            } else if (m < 0.25f) {
                float t = (m - 0.08f) / 0.17f;
                r = 0; g = (uint8_t)(12 + t * 140); b = (uint8_t)(40 + t * 155);
            } else if (m < 0.45f) {
                float t = (m - 0.25f) / 0.20f;
                r = 0; g = (uint8_t)(152 + t * 63); b = (uint8_t)(195 + t * 55);
            } else if (m < 0.65f) {
                float t = (m - 0.45f) / 0.20f;
                r = (uint8_t)(t * 160); g = 215; b = (uint8_t)(250 - t * 240);
            } else if (m < 0.82f) {
                float t = (m - 0.65f) / 0.17f;
                r = (uint8_t)(160 + t * 95); g = (uint8_t)(215 - t * 90); b = 10;
            } else if (m < 0.93f) {
                float t = (m - 0.82f) / 0.11f;
                r = 255; g = (uint8_t)(125 - t * 95); b = 10;
            } else {
                float t = (m - 0.93f) / 0.07f;
                r = 255; g = (uint8_t)(30 + t * 225); b = (uint8_t)(10 + t * 245);
            }
            break;

        case TX500FT8PaletteHeat: // Thermal Infrared: Black -> Deep Red -> Bright Orange -> Gold -> White
            if (m < 0.25f) {
                float t = m / 0.25f;
                r = (uint8_t)(t * 140); g = 0; b = (uint8_t)(t * 15);
            } else if (m < 0.55f) {
                float t = (m - 0.25f) / 0.30f;
                r = (uint8_t)(140 + t * 115); g = (uint8_t)(t * 120); b = 0;
            } else if (m < 0.85f) {
                float t = (m - 0.55f) / 0.30f;
                r = 255; g = (uint8_t)(120 + t * 125); b = (uint8_t)(t * 50);
            } else {
                float t = (m - 0.85f) / 0.15f;
                r = 255; g = (uint8_t)(245 + t * 10); b = (uint8_t)(50 + t * 205);
            }
            break;

        case TX500FT8PaletteDigipan: // Classic DigiPan: Deep Navy -> Electric Cyan -> Yellow -> Red -> White
            if (m < 0.25f) {
                float t = m / 0.25f;
                r = 8; g = (uint8_t)(12 + t * 65); b = (uint8_t)(40 + t * 135);
            } else if (m < 0.55f) {
                float t = (m - 0.25f) / 0.30f;
                r = (uint8_t)(8 + t * 230); g = (uint8_t)(77 + t * 168); b = (uint8_t)(175 - t * 145);
            } else if (m < 0.85f) {
                float t = (m - 0.55f) / 0.30f;
                r = (uint8_t)(238 + t * 17); g = (uint8_t)(245 - t * 205); b = 30;
            } else {
                float t = (m - 0.85f) / 0.15f;
                r = 255; g = (uint8_t)(40 + t * 215); b = (uint8_t)(30 + t * 225);
            }
            break;

        case TX500FT8PaletteLab599Red: // Dark (#121214) -> Charcoal (#26282C) -> Amber (#FFA500) -> Red (#CD1E1E) -> White
            if (m < 0.25f) {
                float t = m / 0.25f;
                r = (uint8_t)(18 + t * (40 - 18));
                g = (uint8_t)(18 + t * (42 - 18));
                b = (uint8_t)(20 + t * (46 - 20));
            } else if (m < 0.60f) {
                float t = (m - 0.25f) / 0.35f;
                r = (uint8_t)(40 + t * (255 - 40));
                g = (uint8_t)(42 + t * (165 - 42));
                b = (uint8_t)(46 + t * (0 - 46));
            } else if (m < 0.85f) {
                float t = (m - 0.60f) / 0.25f;
                r = (uint8_t)(255 - t * (255 - 205));
                g = (uint8_t)(165 - t * (165 - 30));
                b = (uint8_t)(t * 30);
            } else {
                float t = (m - 0.85f) / 0.15f;
                r = (uint8_t)(205 + t * (255 - 205));
                g = (uint8_t)(30 + t * (255 - 30));
                b = (uint8_t)(30 + t * (255 - 30));
            }
            break;

        case TX500FT8PaletteOceanicBlue: // Navy -> Deep Blue -> Cyan -> White
            if (m < 0.33f) {
                float t = m / 0.33f;
                r = 10; g = (uint8_t)(20 + t * 40); b = (uint8_t)(50 + t * 120);
            } else if (m < 0.75f) {
                float t = (m - 0.33f) / 0.42f;
                r = (uint8_t)(t * 60); g = (uint8_t)(60 + t * 180); b = (uint8_t)(170 + t * 85);
            } else {
                float t = (m - 0.75f) / 0.25f;
                r = (uint8_t)(60 + t * 195); g = 240; b = 255;
            }
            break;

        case TX500FT8PalettePhosphorGreen: // Emerald -> Phosphor -> White
            if (m < 0.5f) {
                float t = m / 0.5f;
                r = 10; g = (uint8_t)(25 + t * 150); b = 15;
            } else {
                float t = (m - 0.5f) / 0.5f;
                r = (uint8_t)(t * 220); g = 255; b = (uint8_t)(t * 220);
            }
            break;

        case TX500FT8PalettePlasma:
        default:
            if (m < 0.33f) {
                float t = m / 0.33f;
                r = (uint8_t)(t * 120); g = 10; b = (uint8_t)(50 + t * 130);
            } else if (m < 0.7f) {
                float t = (m - 0.33f) / 0.37f;
                r = (uint8_t)(120 + t * 135); g = (uint8_t)(10 + t * 120); b = (uint8_t)(180 - t * 120);
            } else {
                float t = (m - 0.7f) / 0.3f;
                r = 255; g = (uint8_t)(130 + t * 125); b = (uint8_t)(60 + t * 195);
            }
            break;
    }

    return (0xFF000000) | ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b;
}

static inline uint32_t ColorForTransmitMagnitude(float magnitude) {
    float m = fminf(1.0f, fmaxf(0.0f, magnitude));
    // A stable warm palette makes transmitted audio unmistakable even when
    // the operator has selected a blue or green receive palette.
    uint8_t r = (uint8_t)(22.0f + 233.0f * powf(m, 0.65f));
    uint8_t g = (uint8_t)(10.0f + 229.0f * powf(m, 1.4f));
    uint8_t b = (uint8_t)(22.0f + 167.0f * powf(m, 2.2f));
    return 0xFF000000 | ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b;
}

- (void)appendSpectrumRow:(const float *)magnitudes count:(NSInteger)count {
    if (!magnitudes || count <= 0) return;

    [_bufferLock lock];
    if (!_pixelBuffer) {
        [_bufferLock unlock];
        return;
    }

    int steps = (self.scrollSpeed > 0 && self.scrollSpeed <= 4) ? (int)self.scrollSpeed : 1;
    BOOL txPreview = self.isTransmitting || self.isTuning;
    float peak = 0.0f;
    NSInteger peakBin = 0;
    if (txPreview) {
        for (NSInteger i = 0; i < count; i++) {
            if (magnitudes[i] > peak) { peak = magnitudes[i]; peakBin = i; }
        }
        _currentTransmitToneHz = peak > 0.2f ? (float)peakBin * 3000.0f / (float)count : 0.0f;
    } else {
        _currentTransmitToneHz = 0.0f;
    }
    for (int s = 0; s < steps; s++) {
        // Scroll down: move rows 0..WF_HEIGHT-2 down to rows 1..WF_HEIGHT-1
        memmove(_pixelBuffer + WF_WIDTH, _pixelBuffer, (WF_HEIGHT - 1) * WF_WIDTH * sizeof(uint32_t));

        // Fill top row 0
        float gainVal = (self.gain > 0.05f) ? self.gain : 1.0f;
        // Map Floor to a bounded black point. The former direct subtraction
        // allowed a saved negative value to add 0.3 to every bin and turn
        // ordinary receiver noise into a saturated white band.
        float blackPoint = fmaxf(0.002f, 0.032f + self.contrastFloor * 0.10f);
        for (int x = 0; x < WF_WIDTH; x++) {
            float sourceStart = (float)x * (float)count / (float)WF_WIDTH;
            float sourceEnd = (float)(x + 1) * (float)count / (float)WF_WIDTH;
            int first = MIN((int)floorf(sourceStart), (int)count - 1);
            int last = MIN(MAX(first, (int)ceilf(sourceEnd) - 1), (int)count - 1);
            float rawMag = magnitudes[first];
            // Max pooling preserves a narrow carrier when an upstream spectrum
            // has more bins than the view. Interpolation would blur it.
            for (int idx = first + 1; idx <= last; idx++) {
                rawMag = fmaxf(rawMag, magnitudes[idx]);
            }
            float scaledMag = fmaxf(0.0f, fminf(1.0f, (rawMag - blackPoint) * gainVal * 1.35f));
            _pixelBuffer[x] = txPreview ? ColorForTransmitMagnitude(scaledMag) : ColorForMagnitude(scaledMag, self.palette);
        }
    }
    [_bufferLock unlock];

    [self requestDisplayRefresh];
}

#pragma mark - Drawing

// One frequency marker: a box 50 Hz wide over the waterfall, and a tab on the ruler
// above it that names it and gives its frequency.
//
// The waterfall under the box runs from black to white, so no single colour shows
// against all of it. The outline is therefore two lines: a dark one, and a bright
// one inside it. The dark line carries it over strong signals, the bright one over
// the quiet background. The inside is only lightly tinted, because the point of
// placing the box is to see whether the frequency under it is clear.
- (void)drawMarkerAtFrequency:(float)frequencyHz name:(NSString *)name color:(NSColor *)color
                    lineWidth:(CGFloat)lineWidth waterfall:(NSRect)wfRect bounds:(NSRect)bounds {
    CGFloat left = (CGFloat)frequencyHz / 3000.0 * bounds.size.width;
    CGFloat boxWidth = (MARKER_WIDTH_HZ / 3000.0) * bounds.size.width;
    NSRect box = NSMakeRect(left, wfRect.origin.y, boxWidth, wfRect.size.height);
    CGFloat x = left + boxWidth / 2.0;   // the tab and its pointer sit over the middle of the box

    [[color colorWithAlphaComponent:0.12] setFill];
    NSRectFillUsingOperation(box, NSCompositingOperationSourceOver);

    NSBezierPath *outline = [NSBezierPath bezierPathWithRect:NSInsetRect(box, 0.5, 1.0)];
    outline.lineWidth = lineWidth + 2.0;
    [[NSColor colorWithCalibratedWhite:0.0 alpha:0.75] setStroke];
    [outline stroke];
    outline.lineWidth = lineWidth;
    [color setStroke];
    [outline stroke];

    // The tab, kept inside the view at the edges of the band.
    NSString *text = [NSString stringWithFormat:@"%@ %.0f", name, frequencyHz];
    NSDictionary<NSAttributedStringKey, id> *attributes = _markerTextAttributes ?: @{};
    NSSize textSize = [text sizeWithAttributes:attributes];
    CGFloat tabWidth = textSize.width + 10.0;
    CGFloat rulerBottom = bounds.size.height - RULER_HEIGHT;
    CGFloat tabX = fmax(2.0, fmin(bounds.size.width - tabWidth - 2.0, x - tabWidth / 2.0));
    NSRect tabRect = NSMakeRect(tabX, rulerBottom + 3.0, tabWidth, RULER_HEIGHT - 5.0);

    // A pointer from the tab down to the box, so the two read as one handle.
    NSBezierPath *pointer = [NSBezierPath bezierPath];
    [pointer moveToPoint:NSMakePoint(x - 5.0, rulerBottom + 3.5)];
    [pointer lineToPoint:NSMakePoint(x + 5.0, rulerBottom + 3.5)];
    [pointer lineToPoint:NSMakePoint(x, rulerBottom - 4.0)];
    [pointer closePath];
    [color setFill];
    [pointer fill];

    NSBezierPath *tab = [NSBezierPath bezierPathWithRoundedRect:tabRect xRadius:3.5 yRadius:3.5];
    [tab fill];
    [[NSColor colorWithCalibratedWhite:0.0 alpha:0.35] setStroke];
    tab.lineWidth = 1.0;
    [tab stroke];
    [text drawAtPoint:NSMakePoint(tabRect.origin.x + 5.0, tabRect.origin.y + (tabRect.size.height - textSize.height) / 2.0)
       withAttributes:attributes];
}

// The pointer becomes a left-right arrow over a marker, to show it can be dragged.
- (void)resetCursorRects {
    [super resetCursorRects];
    CGFloat width = self.bounds.size.width;
    if (width <= 0.0) return;
    CGFloat reach = (MARKER_WIDTH_HZ / 2.0 / 3000.0) * width + 4.0;
    for (NSNumber *frequency in @[@(self.rxFrequencyHz), @(self.txFrequencyHz)]) {
        CGFloat x = ((CGFloat)frequency.floatValue + MARKER_WIDTH_HZ / 2.0) / 3000.0 * width;
        NSRect grip = NSIntersectionRect(self.bounds, NSMakeRect(x - reach, 0.0, reach * 2.0, self.bounds.size.height));
        if (!NSIsEmptyRect(grip)) [self addCursorRect:grip cursor:NSCursor.resizeLeftRightCursor];
    }
}

- (void)setRxFrequencyHz:(float)rxFrequencyHz {
    _rxFrequencyHz = rxFrequencyHz;
    [self.window invalidateCursorRectsForView:self];
}

- (void)setTxFrequencyHz:(float)txFrequencyHz {
    _txFrequencyHz = txFrequencyHz;
    [self.window invalidateCursorRectsForView:self];
}

// Where a value on the occupancy curves is drawn, as a fraction of the strip's height.
// The square root gives the quiet end of the scale, where the choices are made, more room.
static CGFloat TX500OccupancyHeight(float value) {
    const float top = 0.40f;
    float v = value < 0.0f ? 0.0f : (value > top ? top : value);
    return (CGFloat)sqrtf(v / top);
}

static NSColor *TX500OccupancyColor(BOOL odd) {
    // Blue for the even slots, amber for the odd: neither is the green of the receive
    // marker or the red of the transmit marker.
    return odd ? [NSColor colorWithCalibratedRed:1.00 green:0.76 blue:0.22 alpha:1.0]
               : [NSColor colorWithCalibratedRed:0.35 green:0.68 blue:1.00 alpha:1.0];
}

// How occupied each kind of slot has been: two stepped curves over the same frequency scale
// as the waterfall below. Low is quiet. The dashed line is the level that counts as a signal;
// a valley under it is a free place. The triangles are the places Clear TX would choose.
- (void)drawOccupancyInRect:(NSRect)strip {
    [[NSColor colorWithCalibratedRed:0.06 green:0.08 blue:0.11 alpha:1.0] setFill];
    NSRectFill(strip);
    [[NSColor colorWithCalibratedWhite:1.0 alpha:0.10] setStroke];
    [NSBezierPath strokeLineFromPoint:NSMakePoint(strip.origin.x, strip.origin.y + 0.5)
                              toPoint:NSMakePoint(NSMaxX(strip), strip.origin.y + 0.5)];

    const NSUInteger cells = 300;
    CGFloat base = strip.origin.y + 2.0;
    CGFloat span = strip.size.height - 6.0;
    CGFloat step = strip.size.width / (CGFloat)cells;
    NSDictionary<NSAttributedStringKey, id> *textBase = _rulerTextAttributes ?: @{};

    BOOL anything = NO;
    for (int kind = 0; kind <= 1; kind++) {
        NSData *data = kind ? self.occupancyOdd : self.occupancyEven;
        if (data.length < cells * sizeof(float)) continue;
        anything = YES;
        const float *values = (const float *)data.bytes;
        CGFloat strength = (self.occupancyEmphasis >= 0 && self.occupancyEmphasis != kind) ? 0.25 : 1.0;
        NSColor *color = TX500OccupancyColor(kind == 1);

        NSBezierPath *line = [NSBezierPath bezierPath];
        NSBezierPath *area = [NSBezierPath bezierPath];
        [area moveToPoint:NSMakePoint(strip.origin.x, base)];
        for (NSUInteger cell = 0; cell < cells; cell++) {
            CGFloat y = base + TX500OccupancyHeight(values[cell]) * span;
            CGFloat x0 = strip.origin.x + (CGFloat)cell * step, x1 = x0 + step;
            if (cell == 0) [line moveToPoint:NSMakePoint(x0, y)]; else [line lineToPoint:NSMakePoint(x0, y)];
            [line lineToPoint:NSMakePoint(x1, y)];
            [area lineToPoint:NSMakePoint(x0, y)];
            [area lineToPoint:NSMakePoint(x1, y)];
        }
        [area lineToPoint:NSMakePoint(NSMaxX(strip), base)];
        [area closePath];
        [[color colorWithAlphaComponent:0.20 * strength] setFill];
        [area fill];
        [[color colorWithAlphaComponent:0.95 * strength] setStroke];
        line.lineWidth = 1.25;
        [line stroke];

        // Its name, at the left.
        NSMutableDictionary<NSAttributedStringKey, id> *nameAttributes = [textBase mutableCopy];
        nameAttributes[NSForegroundColorAttributeName] = [color colorWithAlphaComponent:strength];
        [(kind ? @"odd :15 :45" : @"even :00 :30") drawAtPoint:NSMakePoint(strip.origin.x + 6.0, NSMaxY(strip) - (kind ? 26.0 : 14.0))
                                              withAttributes:nameAttributes];
    }

    if (!anything) {
        NSMutableDictionary<NSAttributedStringKey, id> *waiting = [textBase mutableCopy];
        waiting[NSForegroundColorAttributeName] = [NSColor colorWithCalibratedWhite:1.0 alpha:0.45];
        [@"Listening. How occupied each kind of slot is appears here after about a minute."
            drawAtPoint:NSMakePoint(strip.origin.x + 8.0, strip.origin.y + strip.size.height / 2.0 - 6.0) withAttributes:waiting];
        return;
    }

    // The level that counts as a signal.
    if (self.occupancyThreshold > 0.0f) {
        CGFloat y = base + TX500OccupancyHeight(self.occupancyThreshold) * span;
        NSBezierPath *dashed = [NSBezierPath bezierPath];
        [dashed moveToPoint:NSMakePoint(strip.origin.x, y)];
        [dashed lineToPoint:NSMakePoint(NSMaxX(strip), y)];
        CGFloat pattern[2] = {4.0, 4.0};
        [dashed setLineDash:pattern count:2 phase:0.0];
        dashed.lineWidth = 1.0;
        [[NSColor colorWithCalibratedWhite:1.0 alpha:0.35] setStroke];
        [dashed stroke];
    }

    // The places Clear TX would choose: a triangle over the middle of where the signal would go.
    for (NSDictionary<NSString *, NSNumber *> *gap in self.clearGaps) {
        if (!gap[@"clear"].boolValue) continue;
        BOOL odd = gap[@"kind"].integerValue == 1;
        CGFloat x = strip.origin.x + (gap[@"tx"].doubleValue + MARKER_WIDTH_HZ / 2.0) / 3000.0 * strip.size.width;
        CGFloat top = NSMaxY(strip) - (odd ? 13.0 : 2.0);
        NSBezierPath *triangle = [NSBezierPath bezierPath];
        [triangle moveToPoint:NSMakePoint(x - 5.5, top)];
        [triangle lineToPoint:NSMakePoint(x + 5.5, top)];
        [triangle lineToPoint:NSMakePoint(x, top - 9.0)];
        [triangle closePath];
        [[TX500OccupancyColor(odd) colorWithAlphaComponent:self.clearGapsDimmed ? 0.35 : 1.0] setFill];
        [triangle fill];
        [[NSColor colorWithCalibratedWhite:0.0 alpha:0.6] setStroke];
        triangle.lineWidth = 0.75;
        [triangle stroke];
    }
}

- (void)drawRect:(NSRect)dirtyRect {
    (void)dirtyRect;
    CGContextRef ctx = [[NSGraphicsContext currentContext] CGContext];
    NSRect bounds = self.bounds;

    // 1. Background fill (Dark oceanic navy RF canvas)
    [[NSColor colorWithCalibratedRed:0.06 green:0.08 blue:0.12 alpha:1.0] setFill];
    NSRectFill(bounds);

    NSRect wfRect = NSMakeRect(bounds.origin.x, bounds.origin.y,
                               bounds.size.width, fmax(1.0, bounds.size.height - RULER_HEIGHT - OCCUPANCY_HEIGHT));

    // 2. Render Waterfall Bitmap
    [_bufferLock lock];
    CGColorSpaceRef colorSpace = CGColorSpaceCreateDeviceRGB();
    CGContextRef bitmapCtx = NULL;
    CGImageRef imageRef = NULL;
    float currentTransmitToneHz = _currentTransmitToneHz;
    if (_pixelBuffer && colorSpace) {
        bitmapCtx = CGBitmapContextCreate(_pixelBuffer, WF_WIDTH, WF_HEIGHT, 8,
                                         WF_WIDTH * 4, colorSpace,
                                         kCGImageAlphaNoneSkipFirst | kCGBitmapByteOrder32Little);
    }
    if (bitmapCtx) imageRef = CGBitmapContextCreateImage(bitmapCtx);

    if (imageRef && ctx) {
        CGContextSaveGState(ctx);
        // Preserve individual spectral bins as precise tracks instead of
        // smearing them into broad coloured clouds.
        CGContextSetInterpolationQuality(ctx, kCGInterpolationNone);
        CGContextDrawImage(ctx, NSRectToCGRect(wfRect), imageRef);
        CGContextRestoreGState(ctx);
    }
    if (imageRef) CGImageRelease(imageRef);
    if (bitmapCtx) CGContextRelease(bitmapCtx);
    if (colorSpace) CGColorSpaceRelease(colorSpace);
    [_bufferLock unlock];

    if (self.isTransmitting || self.isTuning) {
        NSRect accent = NSMakeRect(0, NSMaxY(wfRect) - 3.0, bounds.size.width, 3.0);
        NSColor *accentColor = self.isWaitingForReceive ?
            [NSColor colorWithCalibratedRed:0.95 green:0.65 blue:0.18 alpha:0.92] :
            [NSColor colorWithCalibratedRed:0.95 green:0.31 blue:0.15 alpha:0.92];
        [accentColor setFill];
        NSRectFillUsingOperation(accent, NSCompositingOperationSourceOver);

        NSString *title = self.isReceiveRecoveryStalled ? @"⚠ RX NOT CONFIRMED · CHECK RADIO" :
            (self.isWaitingForReceive ? @"◌ WAIT RX · AUDIO MUTED" :
            (self.isTuning ? (self.isSimulationMode ? @"◆ SIM TUNE" : @"◆ TUNE AUDIO") :
             (self.isSimulationMode ? @"▲ SIM TX AUDIO" : @"▲ TX AUDIO PREVIEW")));
        NSDictionary *badgeAttrs = @{
            NSFontAttributeName: [NSFont monospacedSystemFontOfSize:9.0 weight:NSFontWeightBold],
            NSForegroundColorAttributeName: NSColor.whiteColor
        };
        NSSize titleSize = [title sizeWithAttributes:badgeAttrs];
        NSRect badge = NSMakeRect(8.0, NSMaxY(wfRect) - 24.0, titleSize.width + 14.0, 17.0);
        NSColor *badgeColor = self.isWaitingForReceive ?
            [NSColor colorWithCalibratedRed:0.45 green:0.28 blue:0.06 alpha:0.94] :
            [NSColor colorWithCalibratedRed:0.48 green:0.08 blue:0.07 alpha:0.94];
        [badgeColor setFill];
        [[NSBezierPath bezierPathWithRoundedRect:badge xRadius:4.0 yRadius:4.0] fill];
        [title drawAtPoint:NSMakePoint(badge.origin.x + 7.0, badge.origin.y + 3.0) withAttributes:badgeAttrs];

        if (currentTransmitToneHz > 0.0f) {
            CGFloat toneX = (CGFloat)currentTransmitToneHz / 3000.0 * bounds.size.width;
            NSBezierPath *toneMarker = [NSBezierPath bezierPath];
            [toneMarker moveToPoint:NSMakePoint(toneX, NSMaxY(wfRect) - 3.0)];
            [toneMarker lineToPoint:NSMakePoint(toneX - 5.0, NSMaxY(wfRect) - 11.0)];
            [toneMarker lineToPoint:NSMakePoint(toneX + 5.0, NSMaxY(wfRect) - 11.0)];
            [toneMarker closePath];
            [[NSColor colorWithCalibratedRed:1.0 green:0.82 blue:0.31 alpha:1.0] setFill];
            [toneMarker fill];
        }
    }

    // Subtle frequency grid lines across spectrum
    [[NSColor colorWithCalibratedWhite:1.0 alpha:0.08] setStroke];
    for (int hz = 500; hz <= 2500; hz += 500) {
        CGFloat x = (CGFloat)hz / 3000.0 * bounds.size.width;
        [NSBezierPath strokeLineFromPoint:NSMakePoint(x, wfRect.origin.y)
                                  toPoint:NSMakePoint(x, NSMaxY(wfRect))];
    }

    // 3. Render Frequency Ruler (Top Bar) — High-Contrast Clean Theme
    NSRect rulerRect = NSMakeRect(bounds.origin.x, bounds.size.height - RULER_HEIGHT,
                                  bounds.size.width, RULER_HEIGHT);
    [[NSColor colorWithCalibratedWhite:0.95 alpha:1.0] setFill];
    NSRectFill(rulerRect);

    // Ruler Divider
    [[NSColor separatorColor] setStroke];
    NSBezierPath *rulerLine = [NSBezierPath bezierPath];
    rulerLine.lineWidth = 1.0;
    [rulerLine moveToPoint:NSMakePoint(0, bounds.size.height - RULER_HEIGHT)];
    [rulerLine lineToPoint:NSMakePoint(bounds.size.width, bounds.size.height - RULER_HEIGHT)];
    [rulerLine stroke];

    NSDictionary<NSAttributedStringKey, id> *textAttrs = _rulerTextAttributes ?: @{};

    // Frequency Ticks every 500 Hz (0 to 3000 Hz)
    for (int hz = 500; hz <= 3000; hz += 500) {
        CGFloat x = (CGFloat)hz / 3000.0 * bounds.size.width;
        [[NSColor separatorColor] setStroke];
        [NSBezierPath strokeLineFromPoint:NSMakePoint(x, bounds.size.height - RULER_HEIGHT)
                                  toPoint:NSMakePoint(x, bounds.size.height - RULER_HEIGHT + 6.0)];

        NSString *label = [NSString stringWithFormat:@"%d", hz];
        NSSize sz = [label sizeWithAttributes:textAttrs];
        [label drawAtPoint:NSMakePoint(x - sz.width / 2.0, bounds.size.height - RULER_HEIGHT + 7.0)
            withAttributes:textAttrs];
    }

    // The occupancy strip, between the ruler and the waterfall.
    [self drawOccupancyInRect:NSMakeRect(bounds.origin.x, NSMaxY(wfRect), bounds.size.width, OCCUPANCY_HEIGHT)];
    NSRect markerRect = NSMakeRect(wfRect.origin.x, wfRect.origin.y, wfRect.size.width, wfRect.size.height + OCCUPANCY_HEIGHT);

    // 4 and 5. The receive and transmit markers. The transmit one is drawn second, so it
    // stays on top where the two meet.
    [self drawMarkerAtFrequency:self.rxFrequencyHz name:@"RX"
                          color:[NSColor colorWithCalibratedRed:0.16 green:0.90 blue:0.42 alpha:1.0]
                      lineWidth:2.0 waterfall:markerRect bounds:bounds];
    [self drawMarkerAtFrequency:self.txFrequencyHz name:@"TX"
                          color:[NSColor colorWithCalibratedRed:1.00 green:0.27 blue:0.27 alpha:1.0]
                      lineWidth:(self.isTransmitting ? 3.5 : 2.0) waterfall:markerRect bounds:bounds];

    // 6. Callsign Tags HUD Overlay
    if (!self.isTransmitting && !self.isTuning && self.showCallsignTags && self.activeStationTags.count > 0) {
        NSFont *tagFont = [NSFont monospacedSystemFontOfSize:9.0 weight:NSFontWeightBold];
        NSDictionary *cqAttrs = @{
            NSFontAttributeName: tagFont,
            NSForegroundColorAttributeName: [NSColor colorWithCalibratedRed:1.0 green:0.85 blue:0.25 alpha:1.0]
        };
        NSDictionary *callAttrs = @{
            NSFontAttributeName: tagFont,
            NSForegroundColorAttributeName: [NSColor colorWithCalibratedRed:0.25 green:0.85 blue:0.45 alpha:1.0]
        };

        CGFloat tagY = NSMaxY(wfRect) - 18.0;

        for (NSDictionary *tag in self.activeStationTags) {
            float freq = [tag[@"freq"] floatValue];
            NSString *call = tag[@"call"] ?: @"";
            if (call.length == 0 || freq < 100.0f || freq > 2950.0f) continue;

            int snr = [tag[@"snr"] intValue];
            BOOL isCQ = [tag[@"isCQ"] boolValue];
            NSString *tagText = isCQ ? [NSString stringWithFormat:@"CQ %@ %+ddB", call, snr] :
                                       [NSString stringWithFormat:@"%@ %+ddB", call, snr];

            NSDictionary *attrs = isCQ ? cqAttrs : callAttrs;
            NSSize strSize = [tagText sizeWithAttributes:attrs];
            CGFloat tagW = strSize.width + 8.0;
            CGFloat tagH = 14.0;
            CGFloat tagX = (CGFloat)freq / 3000.0 * bounds.size.width - (tagW / 2.0);
            tagX = fmax(4.0, fmin(bounds.size.width - tagW - 4.0, tagX));

            NSRect pillRect = NSMakeRect(tagX, tagY, tagW, tagH);
            NSBezierPath *pill = [NSBezierPath bezierPathWithRoundedRect:pillRect xRadius:3.0 yRadius:3.0];
            [[NSColor colorWithCalibratedRed:0.05 green:0.08 blue:0.12 alpha:0.82] setFill];
            [pill fill];

            NSColor *borderColor = isCQ ?
                [NSColor colorWithCalibratedRed:0.80 green:0.65 blue:0.15 alpha:0.85] :
                [NSColor colorWithCalibratedRed:0.20 green:0.75 blue:0.35 alpha:0.85];
            [borderColor setStroke];
            pill.lineWidth = 1.0;
            [pill stroke];

            NSPoint textPoint = NSMakePoint(tagX + 4.0, tagY + (tagH - strSize.height) / 2.0);
            [tagText drawAtPoint:textPoint withAttributes:attrs];
        }
    }

    // 7. Outer Bezel Border
    [[NSColor separatorColor] setStroke];
    NSBezierPath *bezel = [NSBezierPath bezierPathWithRoundedRect:NSInsetRect(bounds, 0.5, 0.5) xRadius:5.0 yRadius:5.0];
    bezel.lineWidth = 1.0;
    [bezel stroke];
}

#pragma mark - Mouse Click to Tune


- (BOOL)pressAtXTakesTransmitMarker:(CGFloat)x {
    CGFloat width = self.bounds.size.width;
    if (width <= 0.0) return NO;
    // Half of a marker's box (it spans 50 Hz), and a few points either side to make it easy to hit.
    CGFloat reach = (MARKER_WIDTH_HZ / 2.0 / 3000.0) * width + 4.0;
    CGFloat fromTransmit = fabs(x - ((CGFloat)self.txFrequencyHz + MARKER_WIDTH_HZ / 2.0) / 3000.0 * width);
    CGFloat fromReceive = fabs(x - ((CGFloat)self.rxFrequencyHz + MARKER_WIDTH_HZ / 2.0) / 3000.0 * width);
    if (fromTransmit > reach) return NO;
    return fromReceive > reach || fromTransmit < fromReceive;
}

// The marker under the pointer is the one that moves, and it stays the one for the
// whole drag: pressing on the red box and dragging used to move the green one.
- (void)mouseDown:(NSEvent *)event {
    NSPoint loc = [self convertPoint:event.locationInWindow fromView:nil];
    NSUInteger flags = event.modifierFlags & NSEventModifierFlagDeviceIndependentFlagsMask;
    BOOL modifier = (flags & NSEventModifierFlagShift) != 0 || (flags & NSEventModifierFlagOption) != 0;
    BOOL onTransmit = [self pressAtXTakesTransmitMarker:loc.x];
    _dragMovesTransmit = modifier || onTransmit;
    // A box that is pressed on keeps the pointer where it was taken hold of, so it does not
    // jump as the drag begins. A press anywhere else puts the middle of the box under the pointer.
    float pressHz = (float)(fmax(0.0, fmin(1.0, loc.x / fmax(1.0, self.bounds.size.width))) * 3000.0);
    float heldHz = pressHz - (_dragMovesTransmit ? self.txFrequencyHz : self.rxFrequencyHz);
    BOOL onTheBox = (_dragMovesTransmit ? onTransmit : !onTransmit) && heldHz >= -6.0f && heldHz <= (float)MARKER_WIDTH_HZ + 6.0f;
    _dragGripHz = onTheBox ? heldHz : (float)(MARKER_WIDTH_HZ / 2.0);
    [self handleTuneAtPoint:loc isTx:_dragMovesTransmit];
}

- (void)mouseDragged:(NSEvent *)event {
    NSPoint loc = [self convertPoint:event.locationInWindow fromView:nil];
    [self handleTuneAtPoint:loc isTx:_dragMovesTransmit];
}

- (void)rightMouseDown:(NSEvent *)event {
    NSPoint loc = [self convertPoint:event.locationInWindow fromView:nil];
    _dragGripHz = (float)(MARKER_WIDTH_HZ / 2.0);
    [self handleTuneAtPoint:loc isTx:YES]; // Right-click sets TX
}

- (void)rightMouseDragged:(NSEvent *)event {
    NSPoint loc = [self convertPoint:event.locationInWindow fromView:nil];
    [self handleTuneAtPoint:loc isTx:YES];
}

- (void)handleTuneAtPoint:(NSPoint)loc isTx:(BOOL)isTx {
    CGFloat frac = loc.x / self.bounds.size.width;
    frac = fmax(0.0, fmin(1.0, frac));
    float freq = (float)frac * 3000.0f - _dragGripHz;
    freq = roundf(fmaxf(200.0f, fminf(2900.0f, freq)));

    if (isTx) {
        self.txFrequencyHz = freq;
    } else {
        self.rxFrequencyHz = freq;
    }
    self.needsDisplay = YES;

    if (self.onFrequencySelected) {
        self.onFrequencySelected(freq, isTx);
    }
}
@end
