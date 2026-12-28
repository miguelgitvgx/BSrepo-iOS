#import "Menu.h"
#include "Settings.h"
#include <algorithm>

// Vista raíz que deja pasar los toques al juego fuera del menú.
@interface PassView : UIView
@end
@implementation PassView
- (UIView*)hitTest:(CGPoint)p withEvent:(UIEvent*)e {
  UIView* v = [super hitTest:p withEvent:e];
  return v == self ? nil : v;
}
@end

static BSDMenu* gMenu = nil;

@interface BSDMenu () {
  UIWindow* _win;
  PassView* _root;
  UIView* _panel;
  UIButton* _fab;
  BOOL _open;
}
@end

@implementation BSDMenu

+ (UIWindowScene*)activeScene {
  for (UIScene* s in UIApplication.sharedApplication.connectedScenes) {
    if ([s isKindOfClass:UIWindowScene.class] &&
        s.activationState == UISceneActivationStateForegroundActive)
      return (UIWindowScene*)s;
  }
  return nil;
}

+ (void)show {
  if (!gMenu) {
    gMenu = [BSDMenu new];
    [gMenu build];
  }
  UIWindowScene* sc = [self activeScene];
  if (sc && gMenu->_win.windowScene != sc) {
    gMenu->_win.windowScene = sc;
    gMenu->_win.frame = sc.screen.bounds;
  }
  gMenu->_win.hidden = NO;
}

- (void)build {
  const CGRect scr = UIScreen.mainScreen.bounds;
  _win = [[UIWindow alloc] initWithFrame:scr];
  _win.windowLevel = UIWindowLevelAlert + 50;
  _win.backgroundColor = UIColor.clearColor;

  UIViewController* vc = [UIViewController new];
  vc.view.backgroundColor = UIColor.clearColor;
  _win.rootViewController = vc;

  _root = [[PassView alloc] initWithFrame:scr];
  _root.backgroundColor = UIColor.clearColor;
  _root.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;
  [vc.view addSubview:_root];

  _fab = [UIButton buttonWithType:UIButtonTypeSystem];
  _fab.frame = CGRectMake(scr.size.width - 62, 108, 52, 52);
  _fab.layer.cornerRadius = 26;
  _fab.backgroundColor = [UIColor colorWithRed:0.10 green:0.44 blue:0.95 alpha:0.92];
  [_fab setTitle:@"BS" forState:UIControlStateNormal];
  [_fab setTitleColor:UIColor.whiteColor forState:UIControlStateNormal];
  _fab.titleLabel.font = [UIFont systemFontOfSize:16 weight:UIFontWeightHeavy];
  [_fab addGestureRecognizer:[[UIPanGestureRecognizer alloc] initWithTarget:self
                                                                   action:@selector(onDrag:)]];
  [_fab addTarget:self action:@selector(toggle) forControlEvents:UIControlEventTouchUpInside];
  [_root addSubview:_fab];

  _panel = [self makePanel];
  _panel.hidden = YES;
  [_root addSubview:_panel];
}

- (UILabel*)title:(NSString*)t {
  UILabel* l = [UILabel new];
  l.text = t;
  l.textColor = UIColor.whiteColor;
  l.font = [UIFont systemFontOfSize:17 weight:UIFontWeightHeavy];
  l.textAlignment = NSTextAlignmentCenter;
  return l;
}

- (UIStackView*)row:(NSString*)title control:(UIView*)ctrl {
  UILabel* l = [UILabel new];
  l.text = title;
  l.textColor = UIColor.whiteColor;
  l.font = [UIFont systemFontOfSize:13 weight:UIFontWeightMedium];
  UIStackView* r = [[UIStackView alloc] initWithArrangedSubviews:@[l, ctrl]];
  r.axis = UILayoutConstraintAxisHorizontal;
  r.alignment = UIStackViewAlignmentCenter;
  r.distribution = UIStackViewDistributionEqualSpacing;
  return r;
}

- (UISwitch*)sw:(BOOL)on tag:(NSInteger)tag {
  UISwitch* s = [[UISwitch alloc] init];
  s.on = on;
  s.tag = tag;
  s.transform = CGAffineTransformMakeScale(0.8, 0.8);
  [s addTarget:self action:@selector(onSwitch:) forControlEvents:UIControlEventValueChanged];
  return s;
}

- (UISlider*)sl:(float)val min:(float)mn max:(float)mx tag:(NSInteger)tag {
  UISlider* s = [[UISlider alloc] init];
  s.minimumValue = mn;
  s.maximumValue = mx;
  s.value = val;
  s.tag = tag;
  [s.widthAnchor constraintEqualToConstant:140].active = YES;
  [s addTarget:self action:@selector(onSlider:) forControlEvents:UIControlEventValueChanged];
  return s;
}

- (UIView*)makePanel {
  const CGFloat W = 300, H = 468;
  UIView* p = [[UIView alloc] initWithFrame:CGRectMake(0, 0, W, H)];
  p.backgroundColor = [UIColor colorWithWhite:0.07 alpha:0.94];
  p.layer.cornerRadius = 16;
  p.layer.borderWidth = 1;
  p.layer.borderColor = [UIColor colorWithWhite:1 alpha:0.12].CGColor;

  Config& c = cfg();
  UIStackView* st = [[UIStackView alloc] initWithArrangedSubviews:@[
    [self title:@"BSDodge"],
    [self row:@"Autododge"          control:[self sw:c.autododge tag:101]],
    [self row:@"Auto-aim"           control:[self sw:c.aim       tag:102]],
    [self row:@"Xray (TODO)"        control:[self sw:c.xray      tag:103]],
    [self row:@"Kill aura (TODO)"   control:[self sw:c.killaura  tag:104]],
    [self row:@"Suavizado"          control:[self sl:c.smooth    min:0.0f  max:1.0f  tag:201]],
    [self row:@"Lookahead (s)"      control:[self sl:c.lookahead min:0.1f  max:1.0f  tag:202]],
    [self row:@"Alcance aim"        control:[self sl:c.range     min:0.4f  max:2.0f  tag:203]],
    [self row:@"Ping comp (s)"      control:[self sl:c.pingComp  min:0.0f  max:0.15f tag:204]],
  ]];
  st.axis = UILayoutConstraintAxisVertical;
  st.spacing = 12;
  st.alignment = UIStackViewAlignmentFill;
  st.translatesAutoresizingMaskIntoConstraints = NO;
  [p addSubview:st];
  [NSLayoutConstraint activateConstraints:@[
    [st.topAnchor      constraintEqualToAnchor:p.topAnchor      constant:14],
    [st.leadingAnchor  constraintEqualToAnchor:p.leadingAnchor  constant:14],
    [st.trailingAnchor constraintEqualToAnchor:p.trailingAnchor constant:-14],
  ]];
  return p;
}

- (void)layoutPanel {
  if (!_open) return;
  const CGRect scr = _root.bounds;
  const CGFloat w = 300, h = _panel.frame.size.height;
  const CGFloat x = std::max(8.0, scr.size.width - w - 8.0);
  CGFloat y = _fab.frame.origin.y + _fab.frame.size.height + 8.0;
  if (y + h > scr.size.height - 34.0) y = scr.size.height - 34.0 - h;
  if (y < 44.0) y = 44.0;
  _panel.frame = CGRectMake(x, y, w, h);
  [_root bringSubviewToFront:_panel];
}

- (void)toggle {
  _open = !_open;
  _panel.hidden = !_open;
  [self layoutPanel];
}

- (void)onDrag:(UIPanGestureRecognizer*)g {
  UIView* v = g.view;
  const CGPoint t = [g translationInView:_root];
  const CGRect scr = _root.bounds;
  const CGFloat nx = std::min(std::max(v.center.x + t.x, 28.0), scr.size.width - 28.0);
  const CGFloat ny = std::min(std::max(v.center.y + t.y, 80.0), scr.size.height - 90.0);
  v.center = CGPointMake(nx, ny);
  [g setTranslation:CGPointZero inView:_root];
  [self layoutPanel];
}

- (void)onSwitch:(UISwitch*)s {
  Config& c = cfg();
  switch (s.tag) {
    case 101: c.autododge = s.isOn; break;
    case 102: c.aim       = s.isOn; break;
    case 103: c.xray      = s.isOn; break;
    case 104: c.killaura  = s.isOn; break;
  }
  cfgSave();
}

- (void)onSlider:(UISlider*)s {
  Config& c = cfg();
  switch (s.tag) {
    case 201: c.smooth    = s.value; break;
    case 202: c.lookahead = s.value; break;
    case 203: c.range     = s.value; break;
    case 204: c.pingComp  = s.value; break;
  }
  cfgSave();
}

@end
