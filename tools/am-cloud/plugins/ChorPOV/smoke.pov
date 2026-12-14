#version 3.7;
global_settings { assumed_gamma 1.0 }
background { color rgb <0.1,0.1,0.1> }
camera { perspective location <0,0,-5> direction <0,0,1>*1 right <-1,-0,-0> up <0,1,0>*(image_height/image_width) }
light_source { <0,2,-4> color rgb 1 }
mesh2 {
vertex_vectors { 4,
<-1,-1,0>,
<1,-1,0>,
<1,1,0>,
<-1,1,0> }
normal_vectors { 1,
<0,0,-1> }
texture_list { 2,
texture { pigment { color rgb <0.65,0.65,0.65> } finish {
#ifdef (ChorUnlit)
ambient 0 emission 1 diffuse 0
#else
ambient 0.1
#end
 } },
texture { pigment { color rgb <1,0,0> transmit 0 } finish {
#ifdef (ChorUnlit)
ambient 0 emission 1 diffuse 0 specular 0
#else
ambient 0.1 diffuse 0.8 specular 0.25 roughness 0.019
#end
 } } }
face_indices { 2,
<0,1,2>, 1,
<0,2,3>, 1 }
normal_indices { 2,
<0,0,0>,
<0,0,0> }
}
