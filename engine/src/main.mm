#include "renderer.h"
#include "gates.h"
#include "hud.h"
#include "echo.h"
#include "walkthrough.h"
#include <cstdio>

static std::string assets(){
 NSString* path=[[NSBundle mainBundle]resourcePath];
 if([[NSFileManager defaultManager]fileExistsAtPath:[path stringByAppendingPathComponent:@"engine.metal"]])
    return string(path.fileSystemRepresentation)+"/";
 return "data/";
}
static void verifyABI(){if(core_size()!=sizeof(Game)){fprintf(stderr,"C ABI mismatch\n");abort();}}
static void process(Renderer&r,Game&g,overlay::Hud& h,int width,int height,float t,id<CAMetalDrawable> target){
 r.resize(width,height);r.frame(g,t,target,h.draw(g,width,height),!target);
}
static void runPreview(bool demo,bool test=false){
 Renderer r;r.init(assets());Game g{};overlay::Hud h;
 int w=1920,b=1080;
 auto snap=[&](float t){@autoreleasepool{process(r,g,h,w,b,t,nil);}};
 if(!demo){
   core_reset(&g,342,true);snap(1.65);
   core_reset(&g,243,false);
   h.atlas=true;snap(1.55);h.atlas=false;
   g.pos={-69,5};g.yaw=-.28;g.pitch=.05;g.zone=11;snap(1.5);
 }
 core_reset(&g,1618,false);
 if(test){
   verifyWestDoors(r);
   if(roof_height(10,-25)<65 || roof_height(-72,72)>.1 || roof_height(-190,-35)>-18.7)abort();
   for(int k=0;k<2;k++){
      V p=rack_position(k);g.pos=p;g.level=9;
      if(broom_status(&g)!=0)abort();
      g.level=10;
      if(broom_status(&g)!=1 || roof_height(p.x,p.y)>1.1)abort();
   }
   core_reset(&g,1618,false);
   Route tower;
   for(int i=0;i<900;i++)tower.run(g,true);
   tower.report(g);
   core_reset(&g,1618,false);
   Voyage lake;
   for(int i=0;i<1500;i++)lake.run(g);
   lake.report(g);
   core_reset(&g,1618,false);
 }
 constexpr int frames=150*30; // Full circuit and landing at the slower Nimbus cruise speed.
 echo::Replay replay(frames,r.readfile("lake.pcm"),r.readfile("drain.pcm"));
 FlightRun path;path.log=true;path.prepare(g,19);g.sounds=0;
 for(int j=0;j<frames;j++)@autoreleasepool{
    path.run(g);
    if(!test){
      replay.frame(g,j);
      if(demo)h.atlas=(j>=29 && j<106);
      if(!demo&&j==398){h.atlas=true;snap(g.time);h.atlas=false;}
      if(!demo&&g.pending>0&&path.wait==2)fprintf(stderr,"choice %d\n",j);
      if(demo||j==11||j==177||j==214||j==318||j==568||j==800||j==1225||j==2388||j==2451||j==2826||j==3009)snap(g.time);
    }
    g.sounds=0;
 }
 path.report(g);
 if(demo&&!test)[echo::wav(replay.mix) writeToFile:@"qa/preview.wav" atomically:YES];
}
static bool smoke=false;
@interface GameHost:NSObject<NSApplicationDelegate,NSWindowDelegate,MTKViewDelegate>
@end
@implementation GameHost {
 NSWindow* window;MTKView* view;id monitor;
 Renderer r;overlay::Hud ui;Game game;echo::Sound audio;
 double now,menuTime,residue;
 bool keys[128],captured,selecting;int buttons,frames;
}
-(void)releaseCursor {
 if(captured){CGAssociateMouseAndMouseCursorPosition(true);[NSCursor unhide];captured=false;}
}
-(void)updatePointer{
 if(!selecting&&game.mode==LIVE&&window.isKeyWindow&&!smoke){
    if(!captured){[NSCursor hide];CGAssociateMouseAndMouseCursorPosition(false);captured=true;}
 }else [self releaseCursor];
}
-(void)syncInput{
 memset(keys,0,sizeof(keys));buttons=0;selecting=false;ui.x=ui.y=-1;
 [self updatePointer];
}
-(void)upgrade:(int)n{
 if(game.mode!=LIVE || !game.pending || n<0 || n>2)return;
 take_skill(&game,n);
 if(!game.pending){selecting=false;ui.x=ui.y=-1;[self updatePointer];}
}
-(void)start:(BOOL)title{
 ui.atlas=false;ui.audioUntil=0; if(!smoke)audio.sound(!ui.muted,ui.musicOn,title);
 core_reset(&game,smoke?1618:arc4random(),title);residue=0;menuTime=0;[self syncInput];
}
-(void)choose:(int)index{
 if(index<0)return;
 switch(game.mode){

   case TITLE:if(index==0)[self start:NO];break;
   case PAUSE:if(index==0)game.mode=LIVE;else [self start:index==2];break;
   case LOST:[self start:index==1];break;
 }
 [self syncInput];
}
-(void)press:(unsigned)k down:(BOOL)down{
 if(k>127)return;
 keys[k]=down;
 if(!down)return;
 if(game.mode==LIVE&&(k==48||(k==53&&ui.atlas))){
   ui.atlas=!ui.atlas;return;
 }
 if(game.mode==LIVE&&game.pending&&k>=18&&k<=20){[self upgrade:k-18];return;}
 if(k==3){[window toggleFullScreen:nil];return;}
 if(k==46||k==45){
   if(k==46)ui.muted=!ui.muted;
   else ui.musicOn=!ui.musicOn;
   if(!smoke){
     audio.sound(!ui.muted,ui.musicOn,game.mode==TITLE);
     [[NSUserDefaults standardUserDefaults] setBool:!ui.musicOn forKey:@"ScoreOff"];
     [[NSUserDefaults standardUserDefaults] setBool:ui.muted forKey:@"SoundOff"];
   }
   ui.audioUntil=game.time+1.7;return;
 }
 if(k==53){
   if(game.mode==LIVE){game.mode=PAUSE;[self syncInput];}
   else if(game.mode==PAUSE)[self choose:0];
   else if(game.mode==LOST)[self choose:1];
   return;
 }

 if(game.mode!=LIVE){
   if(k==36||k==76||k==49)[self choose:0];
   else if(k==15&&game.mode==PAUSE)[self choose:1];
   return;
 }
 if(k==49&&!game.flying)buttons|=1;
 if(k==15)buttons|=8;
 if(k==14)buttons|=2;
 if(k==12)buttons|=game.flying?1:4;
}
-(NSEvent*)event:(NSEvent*)ev{
 if(!window.isKeyWindow)return ev;
 if(ev.type==NSEventTypeFlagsChanged && game.mode==LIVE){
     selecting=game.pending>0&&(ev.modifierFlags&NSEventModifierFlagOption);
     if(!selecting)ui.x=ui.y=-1;[self updatePointer];return ev;
 }
 if(ev.type==NSEventTypeKeyDown||ev.type==NSEventTypeKeyUp){
   if(ev.modifierFlags&NSEventModifierFlagCommand)return ev;
   if(!ev.isARepeat)[self press:ev.keyCode down:ev.type==NSEventTypeKeyDown];
   return nil;
 }
 if(ev.window!=window)return ev;

 CGPoint p=[view convertPoint:ev.locationInWindow fromView:nil];
 if(game.mode!=LIVE||selecting){
    if(!NSPointInRect(p,view.bounds))return ev;
    float k=1440/view.bounds.size.width;ui.x=p.x*k;
    ui.y=(view.isFlipped?p.y:view.bounds.size.height-p.y)*k;
    if(ev.type==NSEventTypeLeftMouseDown){
      if(selecting)[self upgrade:ui.hit(PICK)];else [self choose:ui.hit(game.mode)];return nil;
    }
 }else{
    if(ev.type==NSEventTypeLeftMouseDown&&ui.atlas){ui.atlas=false;return nil;}
    if(ev.type==NSEventTypeLeftMouseDown){buttons|=1;return nil;}
    if(ev.type==NSEventTypeRightMouseDown){buttons|=2;return nil;}
    if(captured){
      game.yaw+=ev.deltaX*.0029f;
      game.pitch=clamp(game.pitch-float(ev.deltaY)*.0027f,-1.08f,1.07f);
    }
 }
 return ev;
}
-(void)applicationDidFinishLaunching:(NSNotification*)note{
 @autoreleasepool{
  r.init(assets());
  audio.prepare(r.readfile("lake.pcm"),r.readfile("Nocturne.wav"),r.readfile("drain.pcm"));
  NSUserDefaults* prefs=[NSUserDefaults standardUserDefaults];
  ui.musicOn=![prefs boolForKey:@"ScoreOff"];ui.muted=[prefs boolForKey:@"SoundOff"];
  ui.best=(int)[prefs integerForKey:@"ExplorationBest"];
  NSRect bounds=NSScreen.mainScreen.visibleFrame;
  float w=floor(min(1424.,min(bounds.size.width*.94,(bounds.size.height-75)*1.778)));
  NSRect rect=NSMakeRect(0,0,w,round(w*9/16));
  window=[[NSWindow alloc]initWithContentRect:rect styleMask:NSWindowStyleMaskTitled|NSWindowStyleMaskClosable|NSWindowStyleMaskMiniaturizable|NSWindowStyleMaskResizable backing:NSBackingStoreBuffered defer:NO];
  window.releasedWhenClosed=NO;window.title=lore::title;window.acceptsMouseMovedEvents=YES;window.delegate=self;
  window.contentMinSize=NSMakeSize(832,468);window.contentAspectRatio=NSMakeSize(16,9);
  window.collectionBehavior=NSWindowCollectionBehaviorFullScreenPrimary;
  view=[[MTKView alloc]initWithFrame:rect device:r.dev];
  view.colorPixelFormat=MTLPixelFormatBGRA8Unorm;view.framebufferOnly=NO;view.autoResizeDrawable=NO;
  view.preferredFramesPerSecond=60;view.paused=NO;
  window.contentView=view;[window center];
  NSMenu* bar=[NSMenu new];NSMenuItem* app=[bar addItemWithTitle:lore::title action:nil keyEquivalent:@""];
  app.submenu=[NSMenu new];
  [app.submenu addItemWithTitle:[lore::title stringByAppendingString:@" 종료"] action:@selector(terminate:) keyEquivalent:@"q"];NSApp.mainMenu=bar;
  NSEventMask mask=NSEventMaskFlagsChanged|NSEventMaskKeyDown|NSEventMaskKeyUp|NSEventMaskMouseMoved|NSEventMaskLeftMouseDragged|NSEventMaskRightMouseDragged|NSEventMaskLeftMouseDown|NSEventMaskRightMouseDown;
  __weak GameHost* weakSelf=self;
  monitor=[NSEvent addLocalMonitorForEventsMatchingMask:mask handler:^NSEvent*(NSEvent* ev){return [weakSelf event:ev];}];
  [window makeKeyAndOrderFront:nil];[NSApp activateIgnoringOtherApps:YES];
  [self start:YES];now=CACurrentMediaTime();view.delegate=self;
 }
}
-(void)windowDidResignKey:(NSNotification*)note{
 ui.atlas=false;if(game.mode==LIVE)game.mode=PAUSE;[self syncInput];
}
-(void)windowWillClose:(NSNotification*)notification{[self releaseCursor];[NSApp terminate:nil];}
-(BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication*)app{return YES;}
-(void)applicationWillTerminate:(NSNotification*)notification{[self releaseCursor];if(monitor)[NSEvent removeMonitor:monitor];}
-(void)mtkView:(MTKView*)v drawableSizeWillChange:(CGSize)size{}
-(void)drawInMTKView:(MTKView*)v{
 @autoreleasepool{
   auto size=v.bounds.size;if(size.width<32||size.height<32)return;
   double cap=smoke?1280:1920;
   double scale=min(cap/size.width,min(1280./size.height,window.backingScaleFactor));
   CGSize dst=CGSizeMake(round(size.width*scale),round(size.height*scale));
   if(!CGSizeEqualToSize(dst,v.drawableSize))v.drawableSize=dst;
   auto screen=v.currentDrawable;if(!screen)return;
   double t=CACurrentMediaTime(),dt=clamp(t-now,0.,.081);now=t;
   if(smoke){
      dt=1./60;
      if(frames==2){
         bool score=ui.musicOn,muted=ui.muted;
         [self press:45 down:YES];if(ui.musicOn==score||ui.muted!=muted)abort();
         [self press:45 down:YES];[self press:46 down:YES];
         if(ui.muted==muted||ui.musicOn!=score)abort();
         [self press:46 down:YES];
      }
      if(frames==3){[self press:11 down:YES];if(game.mode!=TITLE)abort();}
      if(frames==4)[self press:36 down:YES];
      if(frames==5){[self press:13 down:YES];[self press:48 down:YES];if(!ui.atlas)abort();}
      if(frames==14){if(game.time<.14||game.pos.y>=-14.03f)abort();[self press:48 down:YES];[self press:12 down:YES];}
      if(frames==23)[self press:49 down:YES];
      if(frames==15)[self press:14 down:YES];
      if(frames==49||frames==53)[self press:53 down:YES];
      if(frames==50&&game.mode!=PAUSE)abort();
      if(frames==61){game.xp=game.need;game.mode=LIVE;}
      if(frames==64){
        if(game.mode!=LIVE||game.pending<1||game.time<.907||game.shock<7.0||game.dash<=0.)abort();
        float left=game.nova;
        game.choices[1]=6;[self press:19 down:YES];
        if(game.skills[6]!=1||game.shock!=0.||game.nova<left+2.99f)abort();
        [self press:14 down:YES];[self press:14 down:NO];
      }
      if(frames==75){
        if(game.shock<=0||game.swing<=.02||game.level<2||game.pos.y>=-14.||game.mode!=LIVE)abort();
        game.level=9;game.xp=game.need;game.pos={-46,-35};game.ground=0;
        if(directions(game).count)abort();
        [self press:48 down:YES];
      }
      if(frames==84){
        if(game.level!=10||game.pending<=0||directions(game).goal!=0||!ui.atlas||game.time<1.2)abort();
        [self press:18 down:YES];[self press:48 down:YES];
        game.pos=rack_position(0);
        [self press:15 down:YES];
      }
      if(frames==90){
        if(!game.flying||!game.owns||directions(game).count||ui.atlas)abort();
        fprintf(stderr,"SMOKE PASS y=%.2f kills=%d level=%d dash=%.2f pulse=%.2f\n",game.pos.y,game.kills,game.level,game.dash,game.shock);
        [NSApp terminate:nil];return;
      }
   }
   int before=game.mode;
   if(game.mode==TITLE)menuTime+=dt;
   if(game.mode==LIVE){
     residue+=dt;
     while(residue>=1./120&&game.mode==LIVE){
        game.yaw+=(keys[124]-keys[123])*.019f;
        game.pitch=clamp(game.pitch+(keys[126]-keys[125])*.011f,-1.08f,1.07f);
        step_game(&game,1.f/120,keys[2]-keys[0],keys[13]-keys[1],buttons|(keys[49]?(game.flying?16:1):0)|(keys[8]?32:0)|(keys[14]?2:0));
        buttons=0;residue-=1./120;
     }
     if(before!=game.mode){
       ui.atlas=false;
       [self syncInput];residue=0;
       if(!smoke&&game.mode==LOST&&game.kills>ui.best){
         ui.best=game.kills;[[NSUserDefaults standardUserDefaults]setInteger:ui.best forKey:@"ExplorationBest"];
       }
     }
   }
   if(!smoke&&game.sounds)audio.trigger(game.sounds);
   if(!smoke&&game.mode==LIVE)audio.patrol(game);
   if(!smoke&&game.mode==LIVE)audio.district(game.flying?min(-88.f,game.pos.x):game.pos.x);
   game.sounds=0;
   process(r,game,ui,(int)screen.texture.width,(int)screen.texture.height,game.mode==TITLE?menuTime:game.time,screen);
   frames++;
 }
}
@end
static void bench(){
  Renderer r;r.init(assets());Game g{};overlay::Hud h;core_reset(&g,350,false);g.yaw=0;g.pos.y=-6.8;
  int count=0;double sum=0,peak=0;int largest=0,obs=0,leaps=0,patrol=0;
  for(int j=0;j<120*210;j++){
    if(g.pending>0){
      bool chosen=false;
      for(int id:{2,1,0,3,6,5,4,7})for(int k=0;k<3;k++)if(!chosen&&g.choices[k]==id){take_skill(&g,k);chosen=true;}
    }
    if(g.mode!=LIVE)break;
    // Exercise the contact dodge alongside the travelling ward. The Rust
    // soak test also runs this seed without evasion, for comparison.
    int keys=2;
    if(g.imm<=0 && g.dash<=0 && g.shock>0)
      for(const auto& e:g.enemy)
        if(e.hp>0 && e.fear<=0 && hypotf(e.p.x-g.pos.x,e.p.y-g.pos.y)<(e.kind>=3?2.33f:1.34f)+.6f)keys|=1;
    step_game(&g,1.f/120,sinf(g.time*.458f),cosf(g.time*.458f),keys);
    if(j%134==0)@autoreleasepool{
       if(g.stag.age>3.f && g.nova>0)patrol++;
       int active=0;for(auto&e:g.enemy)if(e.hp>0)active++;largest=max(largest,active);
       r.resize(1920,1080);double start=CACurrentMediaTime();r.frame(g,g.time,nil,h.draw(g,1920,1080));
       if(g.nova>0 && g.stag.scale>.2f){
          if(r.art.spirit.v.empty() || r.art.antlerIndex.empty())abort();
          leaps++;
       }
       double dur=(CACurrentMediaTime()-start)*1000;sum+=dur;if(count>1)peak=max(peak,dur);count++;
       if(g.duel[0].boss>=0||g.duel[1].boss>=0)obs++;
    }
  }
  fprintf(stderr,"game %d time %.2f kills %d sampled %d frames (avg %.2f ms, peak %.2f ms) max crowd %d encounters %d seen in %d frames\n",g.mode,g.time,g.kills,count,sum/count,peak,largest,g.encounters,obs);
  fprintf(stderr,"First-person Patronus visible in %d sampled frames, %d dodges\n",leaps,g.dodged);
  fprintf(stderr,"Patrol samples %d, wave %d, level %d\n",patrol,g.wave,g.level);
  if(g.mode!=LIVE || g.time<209 || g.wave<9 || g.encounters<3 || !obs || !leaps || !patrol)abort();
}
int main(int argc,const char**argv){@autoreleasepool{
 verifyABI();[NSApplication sharedApplication];
 string arg=argc>1?argv[1]:"";smoke=arg=="--smoke";
 if(arg=="--route"){runPreview(true,true);return 0;}
 if(arg=="--bench"){bench();return 0;}
 if(arg=="--preview"||arg=="--demo"){runPreview(arg=="--demo");return 0;}
 [NSApp setActivationPolicy:NSApplicationActivationPolicyRegular];
 GameHost* delegate=[GameHost new];NSApp.delegate=delegate;[NSApp run];(void)delegate;
 return 0;
}}
