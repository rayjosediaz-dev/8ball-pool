#import "PantherPoolViewController.h"
#include "PoolEngine.hpp"
#include <cmath>
#include <memory>
using namespace panther;

@interface PantherTableView : UIView
@property(nonatomic,assign) PoolEngine *engine;
@property(nonatomic,assign) BOOL showPath;
@property(nonatomic,assign) BOOL showRebounds;
@property(nonatomic,assign) CGFloat lineWidth;
@property(nonatomic,assign) CGFloat lineLength;
@property(nonatomic,strong) UIColor *lineColor;
@property(nonatomic,assign) double power;
@property(nonatomic,assign) double spin;
@end
@implementation PantherTableView
- (CGPoint)point:(Vec2)p {
 CGFloat margin=22,w=self.bounds.size.width-2*margin,h=self.bounds.size.height-2*margin;
 if(!self.engine)return CGPointZero;
 double scale=MIN(w/self.engine->settings().width,h/self.engine->settings().height);
 return CGPointMake(CGRectGetMidX(self.bounds)+(p.x-self.engine->settings().width/2)*scale,
                    CGRectGetMidY(self.bounds)+(p.y-self.engine->settings().height/2)*scale);
}
- (void)drawRect:(CGRect)rect {
 if(!self.engine)return;
 CGContextRef c=UIGraphicsGetCurrentContext();
 CGRect table=CGRectInset(self.bounds,14,14);
 [[UIColor colorWithRed:.05 green:.32 blue:.18 alpha:1] setFill];
 UIBezierPath *felt=[UIBezierPath bezierPathWithRoundedRect:table cornerRadius:12];[felt fill];
 [[UIColor colorWithRed:.1 green:.09 blue:.07 alpha:1] setStroke];felt.lineWidth=14;[felt stroke];
 double scale=MIN((self.bounds.size.width-44)/self.engine->settings().width,
                  (self.bounds.size.height-44)/self.engine->settings().height);
 for(Vec2 p:self.engine->pockets()){
  CGPoint center=[self point:p];CGRect circle=CGRectMake(center.x-9,center.y-9,18,18);
  [[UIColor blackColor] setFill];[[UIBezierPath bezierPathWithOvalInRect:circle] fill];
 }
 auto balls=self.engine->balls();
 if(self.showPath&&balls.size()&&balls[0].active){
  PoolEngine predicted=*self.engine;
  bool moving=std::hypot(balls[0].velocity.x,balls[0].velocity.y)>0.001;
  if(!moving){Vec2 direction={1,0};
   if(balls.size()>1)direction=balls[1].position-balls[0].position;
   predicted.shoot(0,direction,self.power,self.spin);}
  auto samples=predicted.predict(3.5,1./60.);
  [self.lineColor setStroke];CGContextSetLineWidth(c,self.lineWidth);
  CGContextSetLineDash(c,0,nullptr,0);
  double drawn=0;
  for(size_t b=0;b<balls.size();++b){
   if(b>0&&!self.showRebounds)continue;
   if(!balls[b].active)continue;
   CGPoint previous=[self point:samples[0].positions[b]];
   CGContextMoveToPoint(c,previous.x,previous.y);
   for(size_t k=1;k<samples.size();++k){
    CGPoint next=[self point:samples[k].positions[b]];
    double delta=std::hypot(next.x-previous.x,next.y-previous.y);
    if(b==0&&drawn+delta>self.lineLength)break;
    if(!samples[k].active[b])break;
    CGContextAddLineToPoint(c,next.x,next.y);drawn+=delta;previous=next;
   }
   CGContextStrokePath(c);
  }
 }
 for(size_t i=0;i<balls.size();++i){if(!balls[i].active)continue;
  CGPoint center=[self point:balls[i].position];
  CGFloat r=MAX(5,self.engine->settings().radius*scale);
  UIColor *color=i==0?[UIColor whiteColor]:(i==8?[UIColor blackColor]:
    [UIColor colorWithHue:fmod(i*0.13,1) saturation:.88 brightness:.95 alpha:1]);
  [color setFill];[[UIBezierPath bezierPathWithOvalInRect:
    CGRectMake(center.x-r,center.y-r,r*2,r*2)] fill];
 }
}
@end

@interface PantherPoolViewController ()
@end
@implementation PantherPoolViewController {
 std::unique_ptr<PoolEngine> _engine;
 PantherTableView *_table;
 UIView *_panel;
 UIButton *_minimize;
 UIButton *_visibilityButton;
 UIButton *_pocketButton;
 NSInteger _selectedPocket;
 UISlider *_powerSlider;
 UISlider *_widthSlider;
 UISlider *_lengthSlider;
 UISegmentedControl *_colors;
 NSMutableDictionary<NSString *,UISwitch *> *_switches;
 CADisplayLink *_link;
}
- (void)viewDidLoad {
 [super viewDidLoad];self.view.backgroundColor=[UIColor colorWithWhite:.035 alpha:1];
 _engine=std::make_unique<PoolEngine>();[self resetBalls];
 _table=[[PantherTableView alloc]initWithFrame:self.view.bounds];
 _table.autoresizingMask=UIViewAutoresizingFlexibleWidth|UIViewAutoresizingFlexibleHeight;
 _table.engine=_engine.get();_table.showPath=YES;_table.showRebounds=YES;
 _table.lineWidth=2;_table.lineLength=900;_table.lineColor=[UIColor greenColor];_table.power=2.0;
 [self.view addSubview:_table];
 _panel=[[UIView alloc]initWithFrame:CGRectMake(12,50,248,520)];
 _panel.backgroundColor=[UIColor colorWithRed:.035 green:.06 blue:.045 alpha:.94];_panel.layer.cornerRadius=14;
 _panel.layer.borderWidth=1;_panel.layer.borderColor=[UIColor systemGreenColor].CGColor;
 [self.view addSubview:_panel];
 _visibilityButton=[UIButton buttonWithType:UIButtonTypeSystem];
 _visibilityButton.frame=CGRectMake(self.view.bounds.size.width-75,48,68,34);
 _visibilityButton.autoresizingMask=UIViewAutoresizingFlexibleLeftMargin;
 [_visibilityButton setTitle:@"Hide" forState:UIControlStateNormal];
 [_visibilityButton addTarget:self action:@selector(toggleVisibility) forControlEvents:UIControlEventTouchUpInside];
 [self.view addSubview:_visibilityButton];
 UILabel *title=[[UILabel alloc]initWithFrame:CGRectMake(14,8,145,30)];title.text=@"PANTHER POOL";
 title.font=[UIFont boldSystemFontOfSize:18];title.textColor=[UIColor systemGreenColor];[_panel addSubview:title];
 _minimize=[UIButton buttonWithType:UIButtonTypeSystem];_minimize.frame=CGRectMake(194,8,42,32);
 [_minimize setTitle:@"−" forState:UIControlStateNormal];
 [_minimize addTarget:self action:@selector(togglePanel) forControlEvents:UIControlEventTouchUpInside];[_panel addSubview:_minimize];
 _pocketButton=[UIButton buttonWithType:UIButtonTypeSystem];_pocketButton.frame=CGRectMake(153,8,40,32);
 [_pocketButton setTitle:@"P1" forState:UIControlStateNormal];
 [_pocketButton addTarget:self action:@selector(nextPocket) forControlEvents:UIControlEventTouchUpInside];
 [_panel addSubview:_pocketButton];
 UIPanGestureRecognizer *drag=[[UIPanGestureRecognizer alloc]initWithTarget:self action:@selector(dragPanel:)];
 [_panel addGestureRecognizer:drag];
 _switches=[NSMutableDictionary dictionary];
 NSArray *names=@[@"Trajectory",@"Rebounds",@"Auto Aim",@"Auto Play",@"Auto Pocket",@"Auto Power",@"Auto Spin"];
 int y=44;
 for(NSString *name in names){
  UILabel *label=[[UILabel alloc]initWithFrame:CGRectMake(14,y,155,31)];
  label.text=name;label.textColor=UIColor.whiteColor;label.font=[UIFont systemFontOfSize:14];[_panel addSubview:label];
  UISwitch *toggle=[[UISwitch alloc]initWithFrame:CGRectMake(185,y,0,0)];
  toggle.transform=CGAffineTransformMakeScale(.72,.72);toggle.onTintColor=UIColor.systemGreenColor;
  toggle.on=YES;[_panel addSubview:toggle];_switches[name]=toggle;
  [toggle addTarget:self action:@selector(refreshControls) forControlEvents:UIControlEventValueChanged];y+=38;
 }
 [self addSlider:&_powerSlider label:@"Power" y:314 min:.35 max:5 value:2];
 [self addSlider:&_widthSlider label:@"Line width" y:360 min:1 max:6 value:2];
 [self addSlider:&_lengthSlider label:@"Line length" y:406 min:100 max:2000 value:900];
 _colors=[[UISegmentedControl alloc]initWithItems:@[@"Green",@"Blue",@"Red"]];
 _colors.frame=CGRectMake(12,453,222,28);_colors.selectedSegmentIndex=0;
 [_colors addTarget:self action:@selector(refreshControls) forControlEvents:UIControlEventValueChanged];[_panel addSubview:_colors];
 UIButton *fire=[UIButton buttonWithType:UIButtonTypeSystem];fire.frame=CGRectMake(11,488,106,27);
 [fire setTitle:@"Shoot" forState:UIControlStateNormal];
 [fire addTarget:self action:@selector(fire) forControlEvents:UIControlEventTouchUpInside];[_panel addSubview:fire];
 UIButton *reset=[UIButton buttonWithType:UIButtonTypeSystem];reset.frame=CGRectMake(125,488,105,27);
 [reset setTitle:@"Reset" forState:UIControlStateNormal];
 [reset addTarget:self action:@selector(reset) forControlEvents:UIControlEventTouchUpInside];[_panel addSubview:reset];
 _link=[CADisplayLink displayLinkWithTarget:self selector:@selector(tick:)];
 [_link addToRunLoop:NSRunLoop.mainRunLoop forMode:NSRunLoopCommonModes];
}
- (void)addSlider:(UISlider * __strong *)output label:(NSString *)label y:(int)y min:(float)min max:(float)max value:(float)value {
 UILabel *caption=[[UILabel alloc]initWithFrame:CGRectMake(12,y,100,19)];
 caption.text=label;caption.font=[UIFont systemFontOfSize:12];caption.textColor=UIColor.whiteColor;[_panel addSubview:caption];
 UISlider *slider=[[UISlider alloc]initWithFrame:CGRectMake(12,y+17,220,20)];
 slider.minimumValue=min;slider.maximumValue=max;slider.value=value;slider.tintColor=UIColor.systemGreenColor;
 [slider addTarget:self action:@selector(refreshControls) forControlEvents:UIControlEventValueChanged];[_panel addSubview:slider];*output=slider;
}
- (void)resetBalls {
 std::vector<Ball> balls;balls.push_back({{.54,.635},{},true});
 for(int row=0;row<5;++row)for(int col=0;col<=row;++col)
  balls.push_back({{1.67+row*.052,.635+(col-row*.5)*.061},{},true});
 _engine->setBalls(std::move(balls));
}
- (void)refreshControls {
 _table.showPath=_switches[@"Trajectory"].on;_table.showRebounds=_switches[@"Rebounds"].on;
 _table.power=_powerSlider.value;_table.lineWidth=_widthSlider.value;_table.lineLength=_lengthSlider.value;
 _table.lineColor=@[[UIColor systemGreenColor],[UIColor systemBlueColor],[UIColor systemRedColor]][_colors.selectedSegmentIndex];
 [_table setNeedsDisplay];
}
- (void)fire {
 AssistOptions opts;opts.autoAim=_switches[@"Auto Aim"].on;opts.autoPlay=_switches[@"Auto Play"].on;
 opts.autoPocket=_switches[@"Auto Pocket"].on;opts.autoPower=_switches[@"Auto Power"].on;
 opts.autoSpin=_switches[@"Auto Spin"].on;opts.fixedSpeed=_powerSlider.value;opts.fixedPocket=(std::size_t)_selectedPocket;
 if(opts.autoPlay){_engine->autoPlay(0,opts);}
 else if(!_engine->balls().empty()&&_engine->balls()[0].active){
  Vec2 d{1,0};if(opts.autoAim){auto p=_engine->planShot(0,opts);if(p.valid)d=p.direction;}
  _engine->shoot(0,d,_powerSlider.value,opts.autoSpin?0.2:0);
 }
 [_table setNeedsDisplay];
}
- (void)nextPocket {
 _selectedPocket=(_selectedPocket+1)%6;
 [_pocketButton setTitle:[NSString stringWithFormat:@"P%ld",(long)_selectedPocket+1] forState:UIControlStateNormal];
}
- (void)toggleVisibility {
 _panel.hidden=!_panel.hidden;
 [_visibilityButton setTitle:_panel.hidden?@"Show":@"Hide" forState:UIControlStateNormal];
}
- (void)reset {[self resetBalls];[_table setNeedsDisplay];}
- (void)tick:(CADisplayLink *)sender {
 double dt=MIN(0.05,MAX(.001,sender.duration));
 _engine->step(dt);[_table setNeedsDisplay];
}
- (void)togglePanel {
 BOOL small=_panel.bounds.size.height>50;
 [UIView animateWithDuration:.22 animations:^{
  CGRect r=self->_panel.frame;r.size.height=small?43:520;self->_panel.frame=r;
  for(UIView *v in self->_panel.subviews)if(v!=self->_minimize&&v.frame.origin.y>40)v.hidden=small;
 }];
 [_minimize setTitle:small?@"+":@"−" forState:UIControlStateNormal];
}
- (void)dragPanel:(UIPanGestureRecognizer *)gesture {
 CGPoint t=[gesture translationInView:self.view];
 _panel.center=CGPointMake(_panel.center.x+t.x,_panel.center.y+t.y);
 [gesture setTranslation:CGPointZero inView:self.view];
}
- (void)viewWillDisappear:(BOOL)animated {
 [super viewWillDisappear:animated];[_link invalidate];_link=nil;
}
@end
