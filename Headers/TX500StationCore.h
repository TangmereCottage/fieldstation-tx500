#import <Foundation/Foundation.h>
#import "TX500VoiceKeyer.h"
NS_ASSUME_NONNULL_BEGIN
FOUNDATION_EXPORT NSString *const TXStationRadioChanged;
// All normal CAT users share this serialized transport. Maintenance tools use
// an exclusive handoff; their binary protocols never share a framed CAT stream.
@interface TX500StationCore : NSObject
@property(nonatomic, readonly, copy) NSString *owner;
@property(nonatomic, readonly, copy) NSDictionary *snapshot;
@property(nonatomic, readonly, copy) NSString *status;
@property(nonatomic, readonly) BOOL ownsTX;
// Kept independently of polling status until the operator confirms physical receive.
@property(nonatomic, readonly, copy) NSString *transmitSafetyNotice;
- (void)acknowledgeTransmitSafetyNotice;
- (void)recordTransmitSafetyNotice:(NSString *)reason;
@property(nonatomic, readonly) NSUInteger queryCount;
@property(nonatomic, readonly) NSUInteger failureCount;
@property(nonatomic, readonly) double lastLatency;
@property(nonatomic, copy, nullable) id (^transportFactory)(NSString *path);
- (BOOL)selectOwner:(NSString *)owner port:(NSString *)path error:(NSError **)error;
// Set while a maintenance tool screen has the serial port to itself (Firmware, Time Sync, Radio
// Screen, CAT Studio and the other tools open the port on their own). The shared connection
// then stays closed whoever asks for it: selectOwner answers NO and opens nothing. Without
// this, any station still running behind the tool screen could take the port back and the tool
// would find it busy. exclusiveRefusal is called (on any thread) with the owner that asked.
@property(atomic) BOOL exclusiveToolActive;
@property(atomic, copy, nullable) void (^exclusiveRefusal)(NSString *owner);
- (nullable NSString *)query:(NSString *)command error:(NSError **)error;
// The deadline is the caller's (kept between 0.05 and 0.8 s); the old form keeps 0.8 s.
- (nullable NSString *)query:(NSString *)command timeout:(NSTimeInterval)timeout error:(NSError **)error;
- (BOOL)send:(NSString *)command owner:(NSString *)owner error:(NSError **)error;
- (BOOL)transmit:(BOOL)active owner:(NSString *)owner error:(NSError **)error;
- (nullable NSDictionary *)readState:(NSError **)error;
- (BOOL)tune:(uint64_t)hz mode:(NSInteger)mode owner:(NSString *)owner error:(NSError **)error;
- (BOOL)releaseOwnedTX:(NSError **)error;
// Returns immediately; CAT work and readback run on the serial safety queue.
- (void)requestReleaseForOwner:(nullable NSString *)owner completion:(nullable void (^)(BOOL confirmed))completion;
- (void)requestReleaseForOwner:(nullable NSString *)owner restoreMode:(NSInteger)mode completion:(nullable void (^)(BOOL confirmed))completion;
- (BOOL)suspend:(NSError **)error;
- (void)forceCloseTransport;
// Drops the serial descriptor and opens a new one on the same port, keeping the owner. For a
// descriptor gone stale after a replug or sleep. NO, and nothing changes, while a transmission
// is owned or unresolved, or before a port and owner are selected.
- (BOOL)reopenTransportIfIdle;
- (id<TX500VoiceRadio>)voiceAdapter;
// One step for a screen change. releaseFirst: the owned TX is released and an unconfirmed RX
// answers NO with nothing changed. closePort (exclusive tools): then suspend, never a forced
// close. Neither: the owner changes only while no TX is owned (a screen that only looks keeps
// the keyed owner).
- (BOOL)handoffToOwner:(NSString *)owner port:(NSString *)path releaseFirst:(BOOL)releaseFirst closePort:(BOOL)closePort error:(NSError **)error;
@end
NS_ASSUME_NONNULL_END
