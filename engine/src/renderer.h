#import <Cocoa/Cocoa.h>
#import <Metal/Metal.h>
#import <MetalKit/MetalKit.h>
#include <string>
#include "model.h"
#include "roof.h"
using std::string;
struct Renderer{
 int w=0,h=0,aw,ah;
 id<MTLCommandQueue> queue;
 id<MTLRenderPipelineState> opaque,skyline,glows,arcs,ghostDepth,ethereal;
 id<MTLDepthStencilState> zstate,readOnly;
 id<MTLComputePipelineState> grade;
 id<MTLBuffer> spires,luminaries,terrain,actors,relics,lines,orbs,spirit,rack;
 id<MTLTexture> base,maps,sky,mirror,d0,d1,film,result,hud;
 State st={};unsigned nv=0,ni=0,backdrop=0;size_t outsideCount=0;
 Art art;
 string root;
id<MTLDevice> dev;
id<MTLTexture> tex(int W,int H,MTLPixelFormat fmt,int arr=0,bool mips=false,int usage=1){
 auto desc=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:fmt width:W height:H mipmapped:mips];
 if(arr){desc.textureType=MTLTextureType2DArray;desc.arrayLength=arr;}
 desc.usage=(MTLTextureUsage)usage;desc.storageMode=usage==1?MTLStorageModeShared:MTLStorageModePrivate;
 return [dev newTextureWithDescriptor:desc];
}
NSData* readfile(string fn){
 auto data=[NSData dataWithContentsOfFile:[NSString stringWithUTF8String:(root+fn).c_str()] options:NSDataReadingMappedIfSafe error:nil];
 if(!data){fprintf(stderr,"file missing %s\n",(root+fn).c_str());exit(3);}return data;
}
void upload(id<MTLTexture> p,string path,int bpp=4){
 @autoreleasepool{
   auto d=readfile(path);
   size_t bytes=p.width*p.height*bpp;
   if(d.length<bytes*p.arrayLength)abort();
   for(int i=0;i<p.arrayLength;++i)
   [p replaceRegion:MTLRegionMake2D(0,0,p.width,p.height) mipmapLevel:0 slice:i withBytes:(const char*)d.bytes+bytes*i bytesPerRow:p.width*bpp bytesPerImage:bytes];
 }
}
void check(NSError* err) {if(err){NSLog(@"%@",err);exit(2);}}
id<MTLRenderPipelineState> pipeline(id<MTLLibrary> l,NSString* vertex, NSString* frag,bool plus,int ghost=0){
 auto pipe=[MTLRenderPipelineDescriptor new];pipe.vertexFunction=[l newFunctionWithName:vertex];pipe.fragmentFunction=[l newFunctionWithName:frag];auto attachment=pipe.colorAttachments[0];
 attachment.pixelFormat=MTLPixelFormatRGBA16Float;pipe.depthAttachmentPixelFormat=MTLPixelFormatDepth32Float;
 if(ghost==1)attachment.writeMask=MTLColorWriteMaskNone;
 if(ghost==2){
    attachment.blendingEnabled=YES;
    attachment.sourceRGBBlendFactor=MTLBlendFactorSourceAlpha;
    attachment.destinationRGBBlendFactor=MTLBlendFactorOneMinusSourceAlpha;
 }
 if(plus){attachment.blendingEnabled=YES;attachment.sourceRGBBlendFactor=MTLBlendFactorOne;attachment.destinationRGBBlendFactor=MTLBlendFactorOne;}
 NSError* e=nil;auto ps=[dev newRenderPipelineStateWithDescriptor:pipe error:&e];check(e);return ps;
}
void verifySteps(){
 // Check every actual tread in the generated mesh against the Rust walking surface.
 // The step top may lead the smooth ramp by half a riser at the centre of a step.
 float found[2][40]={};
 for(size_t j=0;j<art.indoor;j+=3){
   const auto& p=art.stage.v[j];
   if((p.n.w!=-1&&p.n.w!=-2)||p.p.w!=52||fabs(p.n.z)<.99)continue;
   int flight=-int(p.n.w)-1;
   auto b=art.stage.v[j+1].p,c=art.stage.v[j+2].p;
   float t=-(64.f+(min(p.p.y,min(b.y,c.y))+max(p.p.y,max(b.y,c.y)))*.5);
   if(fabs(t)<1.f||max(p.p.y,max(b.y,c.y))-min(p.p.y,min(b.y,c.y))<.5f)continue;
   int k=int((t<0?t+11:t+9)*2);
   if(k<0||k>=40){
      fprintf(stderr,"tread height mismatch %d %d %.2f\n",flight,k,p.p.z);abort();
   }
   found[flight][k]=max(found[flight][k],p.p.z);
 }
 for(int i=0;i<2;i++)for(int k=0;k<40;k++){
    float t=.5f*k-10.75f+(k>=20?2.f:0.f);
    if(fabs(found[i][k]-stair_surface(i,t)-.112f)>.007f){
        fprintf(stderr,"tread height mismatch %d %d %.2f\n",i,k,found[i][k]);abort();
    }
 }
}
void init(string assets){
 root=assets;dev=MTLCreateSystemDefaultDevice();NSError* e=nullptr;
 queue=[dev newCommandQueue];
 auto src=[[NSString alloc]initWithData:readfile("engine.metal") encoding:NSUTF8StringEncoding];
 auto lib=[dev newLibraryWithSource:src options:nil error:&e];check(e);

 auto file=readfile("spires");
 const unsigned* info=(const unsigned*)file.bytes;nv=info[0];ni=info[1];backdrop=info[2];
 if(file.length!=16+20*nv+4*ni||backdrop>ni)abort();
 spires=[dev newBufferWithBytes:info+4 length:file.length-16 options:MTLResourceStorageModeShared];
 skyline=pipeline(lib,@"skyline",@"surface",false);
 opaque=pipeline(lib,@"mesh",@"surface",false);
 ghostDepth=pipeline(lib,@"mesh",@"stagDepth",false,1);
 ethereal=pipeline(lib,@"mesh",@"stagF",false,2);
 glows=pipeline(lib,@"glowV",@"glowF",true);
 arcs=pipeline(lib,@"mesh",@"arcF",true);
 auto dd=[MTLDepthStencilDescriptor new];dd.depthCompareFunction=MTLCompareFunctionLess;dd.depthWriteEnabled=YES;
 zstate=[dev newDepthStencilStateWithDescriptor:dd];
 dd.depthWriteEnabled=NO;dd.depthCompareFunction=MTLCompareFunctionLessEqual;readOnly=[dev newDepthStencilStateWithDescriptor:dd];

 grade=[dev newComputePipelineStateWithFunction:[lib newFunctionWithName:@"grade"] error:&e];check(e);
 base=tex(1024,1024,MTLPixelFormatRGBA8Unorm,12,true);
 maps=tex(512,512,MTLPixelFormatRGBA8Unorm,10,true);
 sky=tex(4096,1024,MTLPixelFormatRGBA16Float,0,true);
 upload(base,"base");upload(maps,"bump");upload(sky,"day.sky",8);
 auto boot=[queue commandBuffer];
 auto bm=[boot blitCommandEncoder];for(auto map:{base,maps,sky})[bm generateMipmapsForTexture:map];[bm endEncoding];[boot commit];
 art.forge();stream(rack,art.antlerIndex);stream(relics,art.held.v);art.place();verifySteps();
 // Six nearby flames for each four-metre lighting cell, selected once at load time.
 vector<F> points;
 for(int z=0;z<14;z++)for(int y=0;y<60;y++)for(int x=0;x<52;x++){
   P q=vec(4*x-170,4*y-98,4*z-18);
   auto lamps=art.beacons;
   std::partial_sort(lamps.begin(),lamps.begin()+6,lamps.end(),[&](F a,F b){return length_squared(a.xyz-q)<length_squared(b.xyz-q);});
   points.insert(points.end(),lamps.begin(),lamps.begin()+6);
 }
 stream(luminaries,points);
 outsideCount=art.stage.v.size()-art.indoor;
 for(size_t i=art.indoor;i<art.stage.v.size();i++)art.stage.v[i].n.w=-6;
 buildAirspace(art,info);
 terrain=[dev newBufferWithBytes:art.stage.v.data() length:art.stage.v.size()*sizeof(Vertex) options:MTLResourceStorageModeShared];
 vector<Vertex>().swap(art.stage.v);
}
void resize(int width,int height){
 if(w==width&&h==height)return;
 w=width;h=height;aw=w;ah=h;int mw=w/2,mh=h/2;
 st.screen=F{float(aw),float(ah),float(w),float(h)};
 mirror=tex(mw,mh,MTLPixelFormatRGBA16Float,0,true,5);
 d0=tex(w,h,MTLPixelFormatDepth32Float,0,false,4);d1=tex(mw,mh,MTLPixelFormatDepth32Float,0,false,4);
 film=tex(w,h,MTLPixelFormatRGBA16Float,0,true,7);
 result=tex(w,h,MTLPixelFormatBGRA8Unorm,0,false,3);
 hud=tex(w,h,MTLPixelFormatRGBA8Unorm,0,false,1);
}
template<class T>void stream(id<MTLBuffer> __strong & buf,const vector<T>& v){
 if(v.empty())return;size_t bytes=v.size()*sizeof(T);
 if(!buf||buf.length<bytes)buf=[dev newBufferWithLength:bytes+bytes/3+1024 options:MTLResourceStorageModeShared];
 memcpy(buf.contents,v.data(),bytes);
}
void frame(const Game&g,float now,id<CAMetalDrawable> screen,const unsigned char* gui,bool readBack=false){
 camera(st,g,now,float(w)/h);art.fill(g,now,st);
 [hud replaceRegion:MTLRegionMake2D(0,0,w,h) mipmapLevel:0 withBytes:gui bytesPerRow:w*4];
 stream(spirit,art.spirit.v);stream(actors,art.body.v);stream(lines,art.fx.v);stream(orbs,art.orbs);
 auto cb=[queue commandBuffer];
 for(int i=1;i>=0;--i){
 st.info.w=i;
 auto rp=[MTLRenderPassDescriptor renderPassDescriptor];
 rp.colorAttachments[0].texture=i?mirror:film;rp.colorAttachments[0].loadAction=MTLLoadActionClear;rp.colorAttachments[0].storeAction=MTLStoreActionStore;
 rp.colorAttachments[0].clearColor=MTLClearColorMake(.012,.016,.024,1);
 rp.depthAttachment.texture=i?d1:d0;rp.depthAttachment.loadAction=MTLLoadActionClear;rp.depthAttachment.storeAction=MTLStoreActionDontCare;
 rp.depthAttachment.clearDepth=1.;
 auto r=[cb renderCommandEncoderWithDescriptor:rp];
 [r setFragmentBuffer:luminaries offset:0 atIndex:3];[r setFragmentTexture:sky atIndex:2];[r setFragmentTexture:i?sky:mirror atIndex:3];
 [r setVertexBytes:art.rig length:sizeof(art.rig) atIndex:3];[r setRenderPipelineState:opaque];[r setFragmentBytes:art.shadows length:sizeof(art.shadows) atIndex:1];[r setFragmentBytes:&art.shadowCount length:4 atIndex:2];[r setDepthStencilState:zstate];[r setVertexBytes:&st length:sizeof(st) atIndex:1];[r setFragmentBytes:&st length:sizeof(st) atIndex:0];
 [r setFragmentTexture:base atIndex:0];[r setFragmentTexture:maps atIndex:1];
 [r setVertexBuffer:terrain offset:0 atIndex:0];
 if(!g.flying&&st.play.eye.y<16&&(st.play.eye.x> -74||(st.play.axis.x>.12&&st.play.eye.x> -110)))[r drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:art.indoor];
 bool gate=st.play.eye.x< -25.5f||(fabs(st.play.eye.y+35)<4.5f&&st.play.axis.x<.21f)||(fabs(st.play.eye.y+64)<4.f&&st.play.eye.z<6.f&&st.play.axis.x<.21f);
 if(gate||g.flying){
   bool fieldVisible=g.flying||st.play.eye.y> -28.f||st.play.axis.y> -.27;
   [r drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:art.indoor vertexCount:(fieldVisible?outsideCount:art.pitchStart-art.indoor)];
   if(!fieldVisible)[r drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:art.pitchEnd vertexCount:art.indoor+outsideCount-art.pitchEnd];
   {
     unsigned n=g.flying||(st.play.eye.x< -28.23f&&st.play.axis.x>-.92)?ni:backdrop;
     [r setRenderPipelineState:skyline];[r setVertexBuffer:spires offset:0 atIndex:0];[r setVertexBuffer:spires offset:nv*16 atIndex:2];
     [r drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:n indexType:MTLIndexTypeUInt32 indexBuffer:spires indexBufferOffset:nv*20];
     [r setRenderPipelineState:opaque];
   }
 }
 if(!art.body.v.empty()){[r setVertexBuffer:actors offset:0 atIndex:0];[r drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:art.body.v.size()];}
 if(!i && g.mode!=TITLE){
    [r setVertexBuffer:relics offset:0 atIndex:0];[r drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:art.held.v.size()];
 }
 // Test the opaque scene first and retain just the nearest fold of
 // silver. The mirror uses the same pose and occlusion as the main view.
 if(!art.spirit.v.empty()){
   [r setVertexBuffer:spirit offset:0 atIndex:0];
   for(int pass=0;pass<2;pass++){
     [r setRenderPipelineState:pass?ethereal:ghostDepth];
     [r setDepthStencilState:pass?readOnly:zstate];
     [r drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:art.antlerIndex.size() indexType:MTLIndexTypeUInt32 indexBuffer:rack indexBufferOffset:0];
   }
 }
 if(i){
   [r endEncoding];
   auto b=[cb blitCommandEncoder];[b generateMipmapsForTexture:mirror];[b endEncoding];continue;
 }
 [r setDepthStencilState:readOnly];
 if(!art.fx.v.empty()){
   [r setRenderPipelineState:arcs];[r setVertexBuffer:lines offset:0 atIndex:0];[r drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:art.fx.v.size()];
 }
 if(!art.orbs.empty()){
   [r setRenderPipelineState:glows];[r setVertexBuffer:orbs offset:0 atIndex:0];[r drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:6 instanceCount:art.orbs.size()];
 }
 [r endEncoding];
 }
 auto bl=[cb blitCommandEncoder];[bl generateMipmapsForTexture:film];[bl endEncoding];
 auto p=[cb computeCommandEncoder];[p setComputePipelineState:grade];[p setBytes:&st length:sizeof(st) atIndex:0];[p setTexture:film atIndex:0];[p setTexture:result atIndex:1];[p setTexture:hud atIndex:2];
 [p dispatchThreads:MTLSizeMake(w,h,1) threadsPerThreadgroup:MTLSizeMake(16,16,1)];[p endEncoding];
 id<MTLBuffer> pixels;
 if(screen||readBack){
   auto out=[cb blitCommandEncoder];
   if(screen)[out copyFromTexture:result toTexture:screen.texture];
   if(readBack){
     pixels=[dev newBufferWithLength:w*h*4 options:MTLResourceStorageModeShared];
     [out copyFromTexture:result sourceSlice:0 sourceLevel:0 sourceOrigin:MTLOriginMake(0,0,0) sourceSize:MTLSizeMake(w,h,1) toBuffer:pixels destinationOffset:0 destinationBytesPerRow:w*4 destinationBytesPerImage:w*h*4];
   }
   [out endEncoding];
 }
 if(screen)[cb presentDrawable:screen];
 [cb commit];[cb waitUntilCompleted];check(cb.error);
 if(readBack)fwrite(pixels.contents,1,w*h*4,stdout);
}
};
