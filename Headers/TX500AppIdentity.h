// What this program calls itself, in one place.
//
// The name is written into logbook files as an ADIF tag, which carries the
// name's length in front of it: <PROGRAMID:13>Field Station. A length that does
// not match makes the file malformed, so the tag is spelled once, here, and the
// CW station tests check the number against the name.
//
// Where the app keeps its files (Application Support/Lab599 Utility) is a
// separate matter and is not derived from this.

#import <Foundation/Foundation.h>

#define TX500_APP_NAME @"Field Station"
#define TX500_ADIF_PROGRAMID @"<PROGRAMID:13>Field Station"
