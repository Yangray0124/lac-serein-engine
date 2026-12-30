// Stable world-space variation. No time or camera-dependent random seed.
float3 rtHash(float2 cell) {
    float3 p = frac(cell.xyx * float3(.1031,.1030,.0973));
    p += dot(p,p.yxz+33.33);
    return frac((p.xxy+p.yzz)*p.zyx);
}
float rtNoise(float2 uv) {
    float2 i=floor(uv), f=frac(uv);
    f=f*f*(3-2*f);
    return lerp(lerp(rtHash(i).x,rtHash(i+float2(1,0)).x,f.x),
                lerp(rtHash(i+float2(0,1)).x,rtHash(i+1).x,f.x),f.y);
}
float2 rtWarp(float2 uv) {
    return float2(rtNoise(uv),rtNoise(uv+float2(37,59)))-0.5;
}
struct LayerSample { float3 albedo; float3 bump; float height; float rough; float ao; };

// Each simplex vertex owns a transform shared by all adjacent triangles.
// Gradients come from continuous coordinates, before the discrete transform.
LayerSample projectLayer(uint ids,float3 p,float3 n) {
    Texture2D baseTex=bindless_textures[NonUniformResourceIndex(descriptor_index(ids & 65535u))];
    Texture2D dataTex=bindless_textures[NonUniformResourceIndex(descriptor_index((ids >> 16u) & 32767u))];
    LayerSample r=(LayerSample)0;
    float3 axisW=max(pow(abs(n),5.0)-0.003,0);
    axisW/=max(dot(axisW,float3(1,1,1)),1e-6);
    float3 dx=ddx(p), dy=ddy(p);
    [loop] for(int axis=0;axis<3;++axis) {
        if(axisW[axis]<=0) continue;
        float3 U=axis==0?float3(0,0,1):float3(1,0,0);
        float3 V=axis==1?float3(0,0,1):float3(0,-1,0);
        float2 uv=float2(dot(p,U),dot(p,V));
        float2 du=float2(dot(dx,U),dot(dx,V)),dv=float2(dot(dy,U),dot(dy,V));
        float2 grid=float2(uv.x-uv.y*0.57735027,uv.y*1.15470054)*1.35;
        float2 cell=floor(grid), f=frac(grid);
        float signCell=1;
        if(f.x+f.y>1){cell+=1; f=1-f; signCell=-1;}
        float3 w=float3(max(0,1-f.x-f.y),f);
        w=w*w;
        w*=axisW[axis]/(w.x+w.y+w.z);
        [loop] for(int j=0;j<3;++j) {
            float2 corner=cell+signCell*float2(j==1?1:0,j==2?1:0);
            float3 seed=rtHash(corner);
            float s,c;
            sincos(seed.z*6.2831853,s,c);
            float2x2 rotation=float2x2(c,-s,s,c);
            float2x2 transform=rotation*(0.88+seed.x*0.24);
            float2 coord=mul(transform,uv)+seed.xy;
            float2 gx=mul(transform,du),gy=mul(transform,dv);
            float4 color=baseTex.SampleGrad(sampler_linear_wrap,coord,gx,gy);
            float4 data=dataTex.SampleGrad(sampler_linear_wrap,coord,gx,gy);
            float2 normalXY=mul(data.xy*2-1,rotation);
            r.albedo+=w[j]*color.rgb*color.rgb;
            r.bump+=w[j]*(U*normalXY.x-V*normalXY.y);
            r.height+=w[j]*color.a;
            r.rough+=w[j]*data.b;
            r.ao+=w[j]*data.a;
        }
    }
    r.bump-=dot(n,r.bump)*n;
    return r;
}
float4 rtHeightWeights(float4 coverage,float4 heights,float width) {
    float4 scores=coverage+heights*0.48;
    float top=max(max(scores.x,scores.y),max(scores.z,scores.w));
    float4 w=coverage*max(0,scores-top+max(width,0.26));
    return w/max(dot(w,float4(1,1,1,1)),1e-6);
}
