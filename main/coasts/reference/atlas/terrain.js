// Rebuild only the selected DEM in a single indexed draw. No animation loop.
const modal=$('relief'),view=$('model')
let terrain,rotation=.27,elevation=.64,hold=null,scaleH=3
function renderer(){
 const gl=view.getContext('webgl2',{antialias:true,alpha:true,preserveDrawingBuffer:true})
 if(!gl) throw Error('此浏览器未启用 WebGL 2，可返回海图查看平面高程。')
 const program=gl.createProgram()
 function stage(type,src){
  const s=gl.createShader(type);gl.shaderSource(s,'#version 300 es\nprecision highp float;\n'+src)
  gl.compileShader(s);if(!gl.getShaderParameter(s,gl.COMPILE_STATUS))throw Error(gl.getShaderInfoLog(s))
  gl.attachShader(program,s)
 }
 stage(gl.VERTEX_SHADER,`
 layout(location=0) in vec3 point;
 uniform vec4 angles;
 uniform vec3 shape;
 out vec3 world;
 void main(){
    float across=point.x*angles.x+point.z*angles.y;
    float north=point.z*angles.x-point.x*angles.y;
    float dy=(point.y-shape.z)*shape.y;
    float up=dy*angles.z+north*angles.w;
    float farZ=north*angles.z-dy*angles.w;
    gl_Position=vec4(across*shape.x,up*shape.x*1.46,farZ*.32,1.);
    world=vec3(point.x,point.y*shape.y,point.z);
 }`)
 stage(gl.FRAGMENT_SHADER,`
 in vec3 world;
 out vec4 color;
 uniform vec3 shape;
 void main(){
   vec3 n=normalize(cross(dFdx(world),dFdy(world)));
   if(n.y<0.)n=-n;
   float h=world.y/shape.y*5000.;
   vec3 plant=mix(vec3(.541,.619,.388),vec3(.288,.469,.301),smoothstep(5.,80.,h));
   vec3 base=mix(plant,vec3(.782,.694,.49),smoothstep(80.,360.,h));
   base=mix(base,vec3(.94,.864,.72),smoothstep(460.,1250.,h));
   float shade=.59+.58*max(0.,dot(n,normalize(vec3(-.76,.81,.37))));
   float contour=1.-smoothstep(.0,.064,abs(fract(h/50.+.5)-.5));
   vec3 ground=base*(shade-.085*contour);
   vec3 sea=mix(vec3(.101,.292,.362),vec3(.169,.488,.496),smoothstep(0.,.83,h));
   color=vec4(mix(sea,ground,smoothstep(.58,1.3,h)),1.);
 }`)
 gl.linkProgram(program);if(!gl.getProgramParameter(program,gl.LINK_STATUS))throw Error(gl.getProgramInfoLog(program))
 gl.useProgram(program);gl.enable(gl.DEPTH_TEST)
 const vertices=gl.createBuffer(),indices=gl.createBuffer()
 gl.bindBuffer(gl.ARRAY_BUFFER,vertices);gl.enableVertexAttribArray(0);gl.vertexAttribPointer(0,3,gl.FLOAT,false,0,0)
 const all=[]
 for(let j=0;j<120;j++) for(let i=0;i<120;i++){const a=j*121+i;all.push(a,a+121,a+1,a+1,a+121,a+122)}
 gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER,indices);gl.bufferData(gl.ELEMENT_ARRAY_BUFFER,new Uint16Array(all),gl.STATIC_DRAW)
 const angle=gl.getUniformLocation(program,'angles'),shape=gl.getUniformLocation(program,'shape')
 const raw=Uint8Array.from(atob(window.hmap),c=>c.charCodeAt(0));window.hmap=null
 const data=new DataView(raw.buffer),p=new Float32Array(121*121*3)
 let last=-1
 return function drawTerrain(){
    if(current.ix!==last){
       last=current.ix
       for(let k=0;k<14641;k++){
         p[k*3]=(k%121-60)/60;p[k*3+2]=(60-Math.floor(k/121))/60
         p[k*3+1]=data.getUint16(2*(last*14641+k),true)/10000
       }
       gl.bufferData(gl.ARRAY_BUFFER,p,gl.DYNAMIC_DRAW)
    }
    const a=Math.cos(rotation),b=Math.sin(rotation),c=Math.cos(elevation),d=Math.sin(elevation)
    const centre=current.peak/15000
    let bound=.01
    for(let i=0;i<p.length;i+=3){
       const x=p[i],y=(p[i+1]-centre)*scaleH,z=p[i+2]
       bound=Math.max(bound,Math.abs(x*a+z*b),1.46*Math.abs(y*c+(z*a-x*b)*d))
    }
    gl.viewport(0,0,view.width,view.height);gl.clear(gl.COLOR_BUFFER_BIT|gl.DEPTH_BUFFER_BIT)
    gl.uniform4f(angle,a,b,c,d);gl.uniform3f(shape,.927/bound,scaleH,centre)
    gl.drawElements(gl.TRIANGLES,all.length,gl.UNSIGNED_SHORT,0)
    $('which').textContent=current.name
    $('bearing').textContent='视向 '+String(((360-Math.round(rotation*180/Math.PI))%360+360)%360).padStart(3,'0')+'°　·　最高约 '+current.peak+' m'
    $('reason').textContent=current.note||'北向为 000°。低地颜色根据高程估算，河道、潮位与历史岸线尚需单独校准。'
 }
}
function refresh(){
 try{terrain??=renderer();terrain()}catch(error){$('reason').textContent=error.message;console.error(error)}
}
$('reveal').onclick=()=>{
 modal.showModal()
 if(terrain){refresh();return}
 const script=document.createElement('script')
 script.src='heights.js';script.onload=refresh;script.onerror=()=>{$('reason').textContent='本地高程数据未载入。'};document.body.appendChild(script)
}
$('close').onclick=()=>modal.close()
$('home').onclick=()=>{rotation=0;elevation=.64;refresh()}
$('gain').onchange=()=>{scaleH=Number($('gain').value);refresh()}
for(const i of [-1,1])$(i<0?'back':'next').onclick=()=>{
 choose(shown[(shown.indexOf(current)+i+shown.length)%shown.length],true);refresh()
}
view.onpointerdown=e=>{hold=[e.clientX,e.clientY,rotation,elevation];view.setPointerCapture(e.pointerId)}
view.onpointermove=e=>{if(hold){
 rotation=hold[2]+(e.clientX-hold[0])*.009
 elevation=Math.min(1.56,Math.max(.07,hold[3]+(e.clientY-hold[1])*.006));refresh()
}}
view.onpointerup=view.onpointercancel=()=>hold=null
