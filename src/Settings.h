#pragma once
#import <Foundation/Foundation.h>

struct Config {
  bool autododge = true;
  bool aim = false;
  bool xray = false;
  bool killaura = false;
  float smooth = 0.55f;
  float lookahead = 0.45f;
  float range = 1.0f;
  float pingComp = 0.03f;
};

inline Config& cfg() { static Config c; return c; }

inline void cfgLoad() {
  NSUserDefaults* d = NSUserDefaults.standardUserDefaults;
  [d registerDefaults:@{
    @"bsd.autododge": @YES, @"bsd.aim": @NO, @"bsd.xray": @NO, @"bsd.killaura": @NO,
    @"bsd.smooth": @0.55, @"bsd.lookahead": @0.45, @"bsd.range": @1.0, @"bsd.ping": @0.03,
  }];
  Config& c = cfg();
  c.autododge = [d boolForKey:@"bsd.autododge"];
  c.aim       = [d boolForKey:@"bsd.aim"];
  c.xray      = [d boolForKey:@"bsd.xray"];
  c.killaura  = [d boolForKey:@"bsd.killaura"];
  c.smooth    = [d floatForKey:@"bsd.smooth"];
  c.lookahead = [d floatForKey:@"bsd.lookahead"];
  c.range     = [d floatForKey:@"bsd.range"];
  c.pingComp  = [d floatForKey:@"bsd.ping"];
}

inline void cfgSave() {
  NSUserDefaults* d = NSUserDefaults.standardUserDefaults;
  Config& c = cfg();
  [d setBool:c.autododge forKey:@"bsd.autododge"];
  [d setBool:c.aim forKey:@"bsd.aim"];
  [d setBool:c.xray forKey:@"bsd.xray"];
  [d setBool:c.killaura forKey:@"bsd.killaura"];
  [d setFloat:c.smooth forKey:@"bsd.smooth"];
  [d setFloat:c.lookahead forKey:@"bsd.lookahead"];
  [d setFloat:c.range forKey:@"bsd.range"];
  [d setFloat:c.pingComp forKey:@"bsd.ping"];
  [d synchronize];
}
