//
//  TX500FT8WaterfallView.h
//  Lab599 Utility
//
//  High-Performance 2D Spectrogram & Scrolling Waterfall View for FT8
//  Features calibrated frequency ruler (200-3000 Hz), RX & TX reticle markers,
//  click-to-tune passband positioning, and Lab599 Signature color palettes.
//

#import <Cocoa/Cocoa.h>

NS_ASSUME_NONNULL_BEGIN

typedef NS_ENUM(NSInteger, TX500FT8Palette) {
    TX500FT8PaletteRainbow = 0,     // SDR Rainbow: Dark Blue -> Cyan -> Green -> Yellow -> Orange -> Red -> White
    TX500FT8PaletteHeat,            // Thermal: Black -> Deep Red -> Orange -> Gold -> White
    TX500FT8PaletteDigipan,         // Classic DigiPan: Deep Navy -> Electric Cyan -> Yellow -> Red
    TX500FT8PaletteLab599Red,       // Lab599 Machined Black -> Amber -> Signature Red -> White
    TX500FT8PaletteOceanicBlue,     // WSJT-X Oceanic: Midnight Blue -> Sky Blue -> White
    TX500FT8PalettePhosphorGreen,   // Tactical CRT: Dark Emerald -> Phosphor Green -> White
    TX500FT8PalettePlasma           // Deep Purple -> Neon Pink -> Orange -> Yellow
};

@interface TX500FT8WaterfallView : NSView

@property (nonatomic, assign) float rxFrequencyHz;
@property (nonatomic, assign) float txFrequencyHz;
@property (nonatomic, assign) BOOL isTransmitting;
@property (nonatomic, assign) BOOL isTuning;
@property (nonatomic, assign) BOOL isSimulationMode;
@property (nonatomic, assign) BOOL isWaitingForReceive;
@property (nonatomic, assign) BOOL isReceiveRecoveryStalled;
@property (nonatomic, assign) TX500FT8Palette palette;
@property (nonatomic, assign) float gain;           // 0.2 to 3.0, default 1.0
@property (nonatomic, assign) float contrastFloor;  // -0.3 to +0.3, default 0.0
@property (nonatomic, assign) NSInteger scrollSpeed; // 1 to 3 rows per frame

// Callsign HUD Overlay Badges
@property (nonatomic, assign) BOOL showCallsignTags;
@property (nonatomic, copy, nullable) NSArray<NSDictionary *> *activeStationTags;

/// How occupied the band has been lately in each kind of slot, drawn as two curves in a
/// strip between the ruler and the waterfall: 300 floats each, one for every 10 Hz from 0
/// to 3000, on the waterfall's own scale. nil until enough has been heard.
@property (nonatomic, copy, nullable) NSData *occupancyEven;
@property (nonatomic, copy, nullable) NSData *occupancyOdd;
/// The level on those curves that counts as a signal: drawn as a dashed line.
@property (nonatomic, assign) float occupancyThreshold;
/// -1 while either kind of slot may be used; 0 or 1 once ours are settled, and the other curve fades.
@property (nonatomic, assign) NSInteger occupancyEmphasis;

/// Places that have been quiet lately, marked with a triangle in that strip, best first. Each is a
/// dictionary with "low" and "high" (the quiet stretch, in Hz), "tx" (where a signal
/// would go in it), "clear" (NO if it is only the least busy place there is), "kind" (0 for the
/// even slots, 1 for the odd) and "single" (YES when only one kind is being shown).
@property (nonatomic, copy, nullable) NSArray<NSDictionary<NSString *, NSNumber *> *> *clearGaps;
/// Drawn faintly: a contact is under way and the transmit frequency is not about to move.
@property (nonatomic, assign) BOOL clearGapsDimmed;

// Click-to-tune callback (isTx = YES if shift-clicked or right-clicked)
@property (nonatomic, copy, nullable) void (^onFrequencySelected)(float freqHz, BOOL isTx);

/// Which marker a press at this horizontal position (view coordinates) takes hold of:
/// YES for the red transmit marker, NO for the green receive marker. A press on a
/// marker's box, or within a few points of it, takes that marker; where the two
/// overlap, the one whose centre is nearer; anywhere else, the receive marker.
- (BOOL)pressAtXTakesTransmitMarker:(CGFloat)x;

// Palette Names for UI Pickers
+ (NSArray<NSString *> *)paletteNames;

// Ingest live spectral magnitudes
- (void)appendSpectrumRow:(const float *)magnitudes count:(NSInteger)count;
- (void)clearWaterfall;

@end

NS_ASSUME_NONNULL_END
