#define XR_USE_PLATFORM_ANDROID
#define XR_USE_GRAPHICS_API_OPENGL_ES
#include <jni.h>
#include <android_native_app_glue.h>
#include <android/log.h>
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES3/gl3.h>
#include <openxr/openxr.h>
#include <openxr/openxr_platform.h>
#include <algorithm>
#include <cstring>
#include "model.hpp"

#define LOG(...) __android_log_print(ANDROID_LOG_INFO,"ApartmentTour",__VA_ARGS__)
#define CHECK(call) do{auto result_=(call);if(XR_FAILED(result_))throw std::runtime_error(std::string(#call)+" : "+std::to_string(result_));}while(0)
static void require(bool ok,const char* text){if(!ok)throw std::runtime_error(text);}
const XrPosef identity={{0,0,0,1},{0,0,0}};
struct Eye{
 XrSwapchain chain=XR_NULL_HANDLE;
 std::vector<XrSwapchainImageOpenGLESKHR> images;
 int w=0,h=0;GLuint depth=0,fbo=0;
};
struct Tour{
 android_app* app;JNIEnv* env;jobject activity;jclass cls;
 jmethodID hud,event;
 EGLDisplay display=EGL_NO_DISPLAY;
 EGLContext context=EGL_NO_CONTEXT;
 EGLSurface surface=EGL_NO_SURFACE;
 EGLConfig config=nullptr;
 XrInstance instance=XR_NULL_HANDLE;
 XrSystemId system=XR_NULL_SYSTEM_ID;
 XrSession session=XR_NULL_HANDLE;
 XrSpace local=XR_NULL_HANDLE,head=XR_NULL_HANDLE,space=XR_NULL_HANDLE;
 bool running=false,focus=false,stop=false,srgb=false,started=false;
 XrTime adjust=0;
 Eye eyes[2];Controls ui;
 GLuint roomProgram=0,hudProgram=0,vbo[2]={},texture=0;
 GLsizei counts[2]={};int lastHud=-1;
 Tour(android_app* a,JNIEnv* e):app(a),env(e),activity(a->activity->clazz){
  cls=env->GetObjectClass(activity);
  hud=env->GetMethodID(cls,"hud","(IIII)[I");
  event=env->GetMethodID(cls,"event","(IIII)V");
 }
 std::string read(const char* name){
  auto f=AAssetManager_open(app->activity->assetManager,name,AASSET_MODE_BUFFER);
  require(f,name);
  std::string s((const char*)AAsset_getBuffer(f),AAsset_getLength(f));
  AAsset_close(f);return s;
 }
 GLuint program(const char* vert,const char* frag){
  GLuint p=glCreateProgram();char log[1024]={};
  for(auto file:{vert,frag}){
   auto src=read(file);auto str=src.c_str();
   GLuint s=glCreateShader(file==vert?GL_VERTEX_SHADER:GL_FRAGMENT_SHADER);
   glShaderSource(s,1,&str,nullptr);glCompileShader(s);
   GLint ok;glGetShaderiv(s,GL_COMPILE_STATUS,&ok);
   if(!ok){glGetShaderInfoLog(s,sizeof log,nullptr,log);throw std::runtime_error(std::string(file)+log);}
   glAttachShader(p,s);glDeleteShader(s);
  }
  glLinkProgram(p);GLint ok;glGetProgramiv(p,GL_LINK_STATUS,&ok);
  if(!ok){glGetProgramInfoLog(p,sizeof log,nullptr,log);throw std::runtime_error(log);}
  return p;
 }
 void graphics(){
  display=eglGetDisplay(EGL_DEFAULT_DISPLAY);
  require(eglInitialize(display,nullptr,nullptr),"EGL display");
  EGLint attr[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT|EGL_WINDOW_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT_KHR,
   EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE};
  EGLConfig configs[128];EGLint count=0;
  require(eglChooseConfig(display,attr,configs,128,&count)&&count,"EGL config");
  for(int i=0;i<count;i++){
   EGLint samples=0;eglGetConfigAttrib(display,configs[i],EGL_SAMPLES,&samples);
   if(!samples){config=configs[i];break;}
  }
  require(config,"EGL samples");
  EGLint attrs[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE};
  context=eglCreateContext(display,config,EGL_NO_CONTEXT,attrs);
  EGLint dim[]={EGL_WIDTH,16,EGL_HEIGHT,16,EGL_NONE};
  surface=eglCreatePbufferSurface(display,config,dim);
  require(context&&surface&&eglMakeCurrent(display,surface,surface,context),"EGL context");
  LOG("Renderer %s",glGetString(GL_RENDERER));
  roomProgram=program("room.vert","room.frag");hudProgram=program("hud.vert","hud.frag");
  glGenBuffers(2,vbo);
  for(int i=0;i<2;i++){
   auto mesh=build(read(i?"studio.csv":"interior.csv"));counts[i]=mesh.size();
   glBindBuffer(GL_ARRAY_BUFFER,vbo[i]);glBufferData(GL_ARRAY_BUFFER,sizeof(Vertex)*mesh.size(),mesh.data(),GL_STATIC_DRAW);
  }
  glGenTextures(1,&texture);glBindTexture(GL_TEXTURE_2D,texture);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
 }
 XrSpace reference(XrReferenceSpaceType type,XrPosef pose=identity){
  XrReferenceSpaceCreateInfo info{XR_TYPE_REFERENCE_SPACE_CREATE_INFO};
  info.referenceSpaceType=type;info.poseInReferenceSpace=pose;
  XrSpace ref;CHECK(xrCreateReferenceSpace(session,&info,&ref));return ref;
 }
 void setup(){
  PFN_xrInitializeLoaderKHR init=nullptr;
  CHECK(xrGetInstanceProcAddr(XR_NULL_HANDLE,"xrInitializeLoaderKHR",(PFN_xrVoidFunction*)&init));
  XrLoaderInitInfoAndroidKHR loader{XR_TYPE_LOADER_INIT_INFO_ANDROID_KHR};
  loader.applicationVM=app->activity->vm;loader.applicationContext=activity;
  CHECK(init((XrLoaderInitInfoBaseHeaderKHR*)&loader));
  XrInstanceCreateInfoAndroidKHR android{XR_TYPE_INSTANCE_CREATE_INFO_ANDROID_KHR};
  android.applicationVM=app->activity->vm;android.applicationActivity=activity;
  const char* extensions[]={XR_KHR_OPENGL_ES_ENABLE_EXTENSION_NAME,XR_KHR_ANDROID_CREATE_INSTANCE_EXTENSION_NAME};
  XrInstanceCreateInfo ci{XR_TYPE_INSTANCE_CREATE_INFO,&android};
  ci.enabledExtensionCount=2;ci.enabledExtensionNames=extensions;
  strcpy(ci.applicationInfo.applicationName,"Apartment Tour");
  ci.applicationInfo.applicationVersion=1;ci.applicationInfo.apiVersion=XR_MAKE_VERSION(1,0,0);
  CHECK(xrCreateInstance(&ci,&instance));
  XrSystemGetInfo info{XR_TYPE_SYSTEM_GET_INFO};info.formFactor=XR_FORM_FACTOR_HEAD_MOUNTED_DISPLAY;
  CHECK(xrGetSystem(instance,&info,&system));
  PFN_xrGetOpenGLESGraphicsRequirementsKHR req;
  CHECK(xrGetInstanceProcAddr(instance,"xrGetOpenGLESGraphicsRequirementsKHR",(PFN_xrVoidFunction*)&req));
  XrGraphicsRequirementsOpenGLESKHR limits{XR_TYPE_GRAPHICS_REQUIREMENTS_OPENGL_ES_KHR};
  CHECK(req(instance,system,&limits));graphics();
  XrGraphicsBindingOpenGLESAndroidKHR bind{XR_TYPE_GRAPHICS_BINDING_OPENGL_ES_ANDROID_KHR};
  bind.display=display;bind.config=config;bind.context=context;
  XrSessionCreateInfo sci{XR_TYPE_SESSION_CREATE_INFO,&bind};sci.systemId=system;
  CHECK(xrCreateSession(instance,&sci,&session));
  local=reference(XR_REFERENCE_SPACE_TYPE_LOCAL);head=reference(XR_REFERENCE_SPACE_TYPE_VIEW);
  uint32_t n=0;CHECK(xrEnumerateSwapchainFormats(session,0,&n,nullptr));
  std::vector<int64_t> formats(n);CHECK(xrEnumerateSwapchainFormats(session,n,&n,formats.data()));
  auto supports=[&](int64_t f){return std::find(formats.begin(),formats.end(),f)!=formats.end();};
  srgb=supports(GL_SRGB8_ALPHA8);require(srgb||supports(GL_RGBA8),"No RGBA swapchain");
  XrViewConfigurationView views[2]={{XR_TYPE_VIEW_CONFIGURATION_VIEW},{XR_TYPE_VIEW_CONFIGURATION_VIEW}};
  CHECK(xrEnumerateViewConfigurationViews(instance,system,XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO,2,&n,views));
  require(n==2,"Stereo required");
  for(int i=0;i<2;i++){
   Eye &e=eyes[i];auto &v=views[i];
   float scale=std::min(1.f,1600.f/std::max(v.recommendedImageRectWidth,v.recommendedImageRectHeight));
   e.w=int(v.recommendedImageRectWidth*scale)&~3;e.h=int(v.recommendedImageRectHeight*scale)&~3;
   XrSwapchainCreateInfo sc{XR_TYPE_SWAPCHAIN_CREATE_INFO};
   sc.width=e.w;sc.height=e.h;sc.sampleCount=sc.faceCount=sc.arraySize=sc.mipCount=1;
   sc.usageFlags=XR_SWAPCHAIN_USAGE_COLOR_ATTACHMENT_BIT|XR_SWAPCHAIN_USAGE_SAMPLED_BIT;
   sc.format=srgb?GL_SRGB8_ALPHA8:GL_RGBA8;
   CHECK(xrCreateSwapchain(session,&sc,&e.chain));
   CHECK(xrEnumerateSwapchainImages(e.chain,0,&n,nullptr));
   e.images.resize(n,{XR_TYPE_SWAPCHAIN_IMAGE_OPENGL_ES_KHR});
   CHECK(xrEnumerateSwapchainImages(e.chain,n,&n,(XrSwapchainImageBaseHeader*)e.images.data()));
   glGenFramebuffers(1,&e.fbo);glGenRenderbuffers(1,&e.depth);
   glBindRenderbuffer(GL_RENDERBUFFER,e.depth);glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,e.w,e.h);
  }
  LOG("OpenXR ready, stereo %dx%d",eyes[0].w,eyes[0].h);
 }
 void record(int code){
  if(code==2&&!started)return;
  env->CallVoidMethod(activity,event,code,ui.apt,ui.room,ui.style());started=code!=2;
 }
 void input(XrTime t,const XrPosef& pose){
  auto q=pose.orientation;auto p=pose.position;
  V direction={-2*(q.x*q.z+q.w*q.y),2*(q.w*q.x-q.y*q.z),2*(q.x*q.x+q.y*q.y)-1};
  if(focus&&!started)record(0);
  int btn=ui.update({p.x,p.y,p.z},direction,t,focus);
  if(btn>=0){
   if(btn>=2)record(2);
   if(btn==3){stop=true;return;}
   ui.select(btn);record(btn==1?1:0);
  }
  int id=((ui.apt*5+ui.room)*3+ui.style())*5+ui.hover+1;
  if(lastHud==id)return;
  lastHud=id;
  auto pixels=(jintArray)env->CallObjectMethod(activity,hud,ui.apt,ui.room,ui.style(),ui.hover);
  require(pixels,"HUD");
  jint* data=env->GetIntArrayElements(pixels,nullptr);
  require(data,"HUD bitmap");
  for(int i=0;i<1280*288;i++){
   uint32_t x=data[i];data[i]=(x&0xff00ff00)|((x&255)<<16)|((x>>16)&255);
  }
  glBindTexture(GL_TEXTURE_2D,texture);
  glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,1280,288,0,GL_RGBA,GL_UNSIGNED_BYTE,data);
  env->ReleaseIntArrayElements(pixels,data,JNI_ABORT);env->DeleteLocalRef(pixels);
 }
 void draw(Eye& e,XrView& view,XrCompositionLayerProjectionView& proj){
  uint32_t index;XrSwapchainImageAcquireInfo ac{XR_TYPE_SWAPCHAIN_IMAGE_ACQUIRE_INFO};
  CHECK(xrAcquireSwapchainImage(e.chain,&ac,&index));
  XrSwapchainImageWaitInfo wi{XR_TYPE_SWAPCHAIN_IMAGE_WAIT_INFO};wi.timeout=XR_INFINITE_DURATION;
  CHECK(xrWaitSwapchainImage(e.chain,&wi));
  glBindFramebuffer(GL_FRAMEBUFFER,e.fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,e.images[index].image,0);
  glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,e.depth);
  require(glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE,"Eye framebuffer");
  glViewport(0,0,e.w,e.h);glClearColor(.52,.67,.82,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
  auto camera=[&](GLuint program){
   glUseProgram(program);auto p=view.pose.position;auto q=view.pose.orientation;auto f=view.fov;
   glUniform3f(glGetUniformLocation(program,"eye"),p.x,p.y,p.z);
   glUniform4f(glGetUniformLocation(program,"q"),-q.x,-q.y,-q.z,q.w);
   glUniform4f(glGetUniformLocation(program,"fov"),tanf(f.angleLeft),tanf(f.angleRight),tanf(f.angleDown),tanf(f.angleUp));
   glUniform1i(glGetUniformLocation(program,"srgb"),srgb);
  };
  glEnable(GL_DEPTH_TEST);camera(roomProgram);
  auto node=spots[ui.apt][ui.room];
  glUniform3f(glGetUniformLocation(roomProgram,"origin"),node[0],node[1],1.55f);
  glUniform2f(glGetUniformLocation(roomProgram,"heading"),cosf(node[2]),sinf(node[2]));
  glUniform1f(glGetUniformLocation(roomProgram,"studioPlan"),ui.apt);
  glUniform4fv(glGetUniformLocation(roomProgram,"finish"),1,ui.styles[ui.apt]);
  glUniform1f(glGetUniformLocation(roomProgram,"balcony"),ui.styles[ui.apt][4]);
  glBindBuffer(GL_ARRAY_BUFFER,vbo[ui.apt]);
  for(int i=0;i<4;i++){glEnableVertexAttribArray(i);glVertexAttribPointer(i,i==3?2:3,GL_FLOAT,GL_FALSE,sizeof(Vertex),(void*)(uintptr_t)(i*12));}
  glDrawArrays(GL_TRIANGLES,0,counts[ui.apt]);
  for(int i=0;i<4;i++)glDisableVertexAttribArray(i);
  glDisable(GL_DEPTH_TEST);camera(hudProgram);glBindTexture(GL_TEXTURE_2D,texture);
  glUniform1i(glGetUniformLocation(hudProgram,"panel"),0);
  glUniform2f(glGetUniformLocation(hudProgram,"cursor"),ui.u,ui.v);
  glUniform1f(glGetUniformLocation(hudProgram,"progress"),ui.progress);
  glDrawArrays(GL_TRIANGLE_STRIP,0,4);
  GLenum depth=GL_DEPTH_ATTACHMENT;glInvalidateFramebuffer(GL_FRAMEBUFFER,1,&depth);
  glBindFramebuffer(GL_FRAMEBUFFER,0);glFlush();
  XrSwapchainImageReleaseInfo ri{XR_TYPE_SWAPCHAIN_IMAGE_RELEASE_INFO};CHECK(xrReleaseSwapchainImage(e.chain,&ri));
  proj.pose=view.pose;proj.fov=view.fov;proj.subImage.swapchain=e.chain;proj.subImage.imageRect.extent={e.w,e.h};
 }
 bool render(XrTime t,XrCompositionLayerProjectionView* pv){
  if(adjust&&t>=adjust){if(space)xrDestroySpace(space);space=XR_NULL_HANDLE;adjust=0;ui.hover=-1;}
  XrSpaceLocation loc{XR_TYPE_SPACE_LOCATION};
  if(!space){
   CHECK(xrLocateSpace(head,local,t,&loc));
   if(!(loc.locationFlags&XR_SPACE_LOCATION_ORIENTATION_VALID_BIT))return false;
   auto q=loc.pose.orientation;
   float yaw=atan2f(2*(q.x*q.z+q.w*q.y),1-2*(q.x*q.x+q.y*q.y));
   auto pose=identity;pose.orientation={0,sinf(yaw*.5f),0,cosf(yaw*.5f)};
   if(loc.locationFlags&XR_SPACE_LOCATION_POSITION_VALID_BIT)pose.position=loc.pose.position;
   space=reference(XR_REFERENCE_SPACE_TYPE_LOCAL,pose);
  }
  CHECK(xrLocateSpace(head,space,t,&loc));
  if(!(loc.locationFlags&XR_SPACE_LOCATION_ORIENTATION_VALID_BIT)){ui.hover=-1;return false;}
  XrViewLocateInfo li{XR_TYPE_VIEW_LOCATE_INFO};li.space=space;li.displayTime=t;
  li.viewConfigurationType=XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;
  XrViewState state{XR_TYPE_VIEW_STATE};XrView views[2]={{XR_TYPE_VIEW},{XR_TYPE_VIEW}};uint32_t count=0;
  CHECK(xrLocateViews(session,&li,&state,2,&count,views));
  if(count!=2||!(state.viewStateFlags&XR_VIEW_STATE_ORIENTATION_VALID_BIT))return false;
  input(t,loc.pose);if(stop)return false;
  for(int i=0;i<2;i++)draw(eyes[i],views[i],pv[i]);
  return true;
 }
 void frame(){
  XrFrameState fs{XR_TYPE_FRAME_STATE};XrFrameWaitInfo wi{XR_TYPE_FRAME_WAIT_INFO};
  CHECK(xrWaitFrame(session,&wi,&fs));
  XrFrameBeginInfo bi{XR_TYPE_FRAME_BEGIN_INFO};CHECK(xrBeginFrame(session,&bi));
  XrCompositionLayerProjectionView pv[2]={{XR_TYPE_COMPOSITION_LAYER_PROJECTION_VIEW},{XR_TYPE_COMPOSITION_LAYER_PROJECTION_VIEW}};
  XrCompositionLayerProjection layer{XR_TYPE_COMPOSITION_LAYER_PROJECTION};
  bool valid=fs.shouldRender&&render(fs.predictedDisplayTime,pv);
  if(!valid)ui.hover=-1;
  layer.space=space;layer.viewCount=2;layer.views=pv;
  auto base=reinterpret_cast<const XrCompositionLayerBaseHeader*>(&layer);
  XrFrameEndInfo end{XR_TYPE_FRAME_END_INFO};end.displayTime=fs.predictedDisplayTime;
  end.environmentBlendMode=XR_ENVIRONMENT_BLEND_MODE_OPAQUE;
  if(valid){end.layerCount=1;end.layers=&base;}
  CHECK(xrEndFrame(session,&end));
 }
 void run(){
  while(!stop&&!app->destroyRequested){
   pump(app,running?0:15);
   if(app->destroyRequested)break;
   XrEventDataBuffer ev{XR_TYPE_EVENT_DATA_BUFFER};
   while(xrPollEvent(instance,&ev)==XR_SUCCESS){
    if(ev.type==XR_TYPE_EVENT_DATA_INSTANCE_LOSS_PENDING)stop=true;
    if(ev.type==XR_TYPE_EVENT_DATA_REFERENCE_SPACE_CHANGE_PENDING)adjust=((XrEventDataReferenceSpaceChangePending*)&ev)->changeTime;
    if(ev.type==XR_TYPE_EVENT_DATA_SESSION_STATE_CHANGED){
     auto s=((XrEventDataSessionStateChanged*)&ev)->state;LOG("Session state %d",int(s));
     focus=s==XR_SESSION_STATE_FOCUSED;
     if(!focus)ui.hover=-1;
     if(s==XR_SESSION_STATE_READY&&!running){
      XrSessionBeginInfo begin{XR_TYPE_SESSION_BEGIN_INFO};begin.primaryViewConfigurationType=XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;
      CHECK(xrBeginSession(session,&begin));running=true;
     }
     if(s==XR_SESSION_STATE_STOPPING&&running){CHECK(xrEndSession(session));running=false;}
     if(s==XR_SESSION_STATE_EXITING||s==XR_SESSION_STATE_LOSS_PENDING)stop=true;
    }
    ev={XR_TYPE_EVENT_DATA_BUFFER};
   }
   if(!stop&&running)frame();
  }
 }
 static void pump(android_app* a,int wait){
  int events;android_poll_source* src=nullptr;
  while(ALooper_pollOnce(wait,nullptr,&events,(void**)&src)>=0){
   if(src)src->process(a,src);
   if(a->destroyRequested)return;
   wait=0;src=nullptr;
  }
 }
 ~Tour(){
  if(env->ExceptionCheck())env->ExceptionClear();
  if(started)record(2);
  for(auto &e:eyes){
   if(e.fbo)glDeleteFramebuffers(1,&e.fbo);
   if(e.depth)glDeleteRenderbuffers(1,&e.depth);
   if(e.chain)xrDestroySwapchain(e.chain);
  }
  for(auto s:{space,head,local})if(s)xrDestroySpace(s);
  if(session)xrDestroySession(session);
  if(instance)xrDestroyInstance(instance);
  if(display){
   eglMakeCurrent(display,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);
   if(surface)eglDestroySurface(display,surface);
   if(context)eglDestroyContext(display,context);
   eglTerminate(display);
  }
  env->DeleteLocalRef(cls);
 }
};
void android_main(android_app* app){
 auto vm=app->activity->vm;JNIEnv* env=nullptr;
 vm->AttachCurrentThread(&env,nullptr);
 try{
  while(!app->destroyRequested&&(!app->window||app->activityState!=APP_CMD_RESUME))Tour::pump(app,100);
  if(!app->destroyRequested){Tour tour(app,env);tour.setup();tour.run();}
 }catch(const std::exception& e){
  LOG("Error: %s",e.what());env->ExceptionClear();
  auto cls=env->GetObjectClass(app->activity->clazz);
  auto fx=env->GetMethodID(cls,"failure","(Ljava/lang/String;)V");
  env->CallVoidMethod(app->activity->clazz,fx,env->NewStringUTF(e.what()));
 }
 if(!app->destroyRequested)ANativeActivity_finish(app->activity);
 while(!app->destroyRequested)Tour::pump(app,100);
 vm->DetachCurrentThread();
}
