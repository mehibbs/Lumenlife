"""Author the analytic atmosphere and liquid lens used in The First Tide."""
import os
import sys
import unreal as ue

HERE = os.path.dirname(os.path.abspath(__file__))
if HERE not in sys.path:
    sys.path.insert(0, HERE)
from BuildLumeMaterials import Surface, ASSETS, FOLDER, LIB

# A projection ray in planet-centred units drives both the surface and its
# independently intersected cloud shells. The colour stays linear, including
# highlights, until the normal UE exposure, bloom and tone mapping pass.
ORBIT = r"""
struct FFirstTide
{
    float2 turn(float2 p, float a)
    {
        float u, v;
        sincos(a, u, v);
        return float2(p.x*v - p.y*u, p.x*u + p.y*v);
    }

    // A fixed lattice prevents scintillation while the camera is moving.
    // Cubic interpolation also gives an analytic gradient for wave slopes.
    float4 cells(float2 i)
    {
        float4 x = i.x + float4(0,1,0,1);
        float4 y = i.y + float4(0,0,1,1);
        x = frac(x*.1031);
        y = frac(y*.11369);
        float4 z = frac((i.x+float4(0,1,0,1))*.13787);
        float4 d = x*(y+19.19) + y*(z+19.19) + z*(x+19.19);
        return frac((x+y+2.*d)*(z+d));
    }

    float3 slope(float2 p)
    {
        float4 c = cells(floor(p));
        float2 f = frac(p);
        float2 u = f*f*(3.-2.*f);
        float2 a = lerp(c.xz,c.yw,u.x);
        return float3(lerp(a.x,a.y,u.y),6.*f*(1.-f)*
            float2(lerp(c.y-c.x,c.w-c.z,u.y),a.y-a.x));
    }

    float n(float2 p)
    {
        return slope(p).x;
    }

    float2 stepOctave(float2 p)
    {
        return float2(p.x*1.65+p.y*1.27,p.y*1.65-p.x*1.27)+float2(3.28,7.65);
    }

    float mist(float2 p)
    {
        float a=n(p);
        p=stepOctave(p);
        float b=n(p);
        p=stepOctave(p);
        return a*.51+b*.27+n(p)*.145+n(stepOctave(p))*.075;
    }

    float3 stars(float2 p, float density, float size)
    {
        float4 f=cells(floor(p));
        float2 q=frac(p)-.5+.66*(f.yz-.5);
        float hot = smoothstep(1.-density,1.,f.x);
        float d=dot(q,q)/(size*size);
        return (1.-smoothstep(.14,.169,length(q)))*lerp(float3(.39,.59,1.),float3(1.,.73,.42),f.w*f.w)
              * hot * (exp2(-d)+.045*exp2(-d*.089));
    }

    float3 space(float2 p,float t)
    {
        float2 w=turn(p,.36);
        float2 q=w*float2(3.3,8.7)+float2(13.8,4.);
        float band=mist(q);
        float detail=mist(q*3.7+band*1.27);
        float track=abs(w.y-.079+.071*(detail-.5)+.19*(band-.5));
        float lace=1.-smoothstep(.15,.84,detail);
        float glitter=exp2(-13.*track)*(.42+1.7*lace*lace);
        float3 night=float3(.0028,.005,.019);
        float3 sky=night+lerp(float3(.007,.038,.074),float3(.087,.024,.107),band)
            *(glitter+.16)*(.24+band);
        sky+=stars(p*267.,.028,.117)*.84 + stars(p*123.+.314,.029,.078)*1.64
            + stars(p*42.+.219,.036,.052)*1.86;
        // A nearly eclipsed companion. Only the silver crescent is lit.
        float2 m=turn((p-float2(-.306,.126))/.059,-.26);
        float r=length(m);
        float z=sqrt(saturate(1.-r*r));
        float l=saturate(dot(float3(m,z),float3(.826,-.17,-.537)));
        float v=m.y+.087*z+.043*n(m*4.+23.);
        float3 stripes=lerp(float3(.18,.27,.59),float3(.98,.55,.3),
             .46+.22*sin(v*8.7)+.17*sin(v*19.)+.052*sin(v*62.));
        float3 body=night+stripes*(.013+.67*l+.124*exp2(-z*12.));
        sky=lerp(sky,body,1.-smoothstep(.99,1.01,r));
        sky+=float3(.097,.21,.46)*(.45+saturate(m.x))*exp2(-32.*abs(r-1.));
        return sky;
    }

    // Stable near root of an atmosphere sphere. h=0 is mean sea level.
    float hit(float h,float radiusHeight,float mu)
    {
        float b=mu*(1.+h);
        float c=(h-radiusHeight)*(2.+h+radiusHeight);
        return c / max(.00001,b+sqrt(max(0.,b*b-c)));
    }

    float3 archipelago(float2 p,float sunlight,float t)
    {
        float2 u=p*6.9+float2(31.,17.);
        float2 warp=float2(mist(u),mist(u+float2(1.9,-4.2)))-.5;
        u+=warp*1.13;
        float shelf=mist(u*1.17);
        float breaks=mist(u*9.4+shelf*1.5);
        float depth=shelf+.19*(breaks-.5);
        float cyan=smoothstep(.29,.61,depth);
        float3 basin=lerp(float3(.004,.012,.043),float3(.006,.135,.235),cyan);
        float lit=exp2(-34.*abs(depth-.54));
        float glint=smoothstep(.37,.87,n(u*61.));
        basin+=float3(.008,.47,.59)*lit*(.06+glint*.34+breaks*breaks*.29);
        return basin*(.61+.68*sunlight);
    }

    float shade(float2 p,float lod)
    {
        float a=n(p);
        p=stepOctave(p);
        float b=n(p);
        p=stepOctave(p);
        float c=lerp(n(p),.5,saturate(lod*6.));
        p=stepOctave(p);
        float d=lerp(n(p),.5,saturate(lod*13.));
        return .54*a+.26*b+.14*c+.06*d;
    }

    // March a thin, multi-scale weather layer. Every slice has a distinct
    // perspective intersection. A displaced sample estimates shadowing
    // along the grazing light, revealing the silver side of the cloud.
    float3 deck(float3 sea,float2 dir,float down,float h,float3 sun,
                float sunlit,float2 drift,float closeSun,float t,float footprint)
    {
        float trans=1.;
        float3 cloud=0.;
        float intensity=smoothstep(3.55,5.1,t);
        float3 amber=float3(1.,.494,.208);
        float3 blue=float3(.054,.135,.254);
        float3 warm=lerp(float3(.35,.53,.8),amber,closeSun*.95);
        float3 low=blue*(.39+1.3*sunlit)+float3(.016,.011,.034)*intensity;
        float3 high=warm*(.34+2.28*sunlit+.25*intensity)+amber*closeSun*(.19+1.57*intensity);
        [loop] for(int j=0;j<6;++j)
        {
            float u=float(j)/5.;
            float height=.00152-u*.00091;
            float dist=hit(h,height,down);
            float2 q=dir*dist+drift;
            float2 v=q*6.4+float2(8.4,1.25);
            float2 twist=float2(n(v),n(v+5.32))-.5;
            float2 sampleAt=v+twist*.84;
            float broad=shade(sampleAt,.0);
            float2 at=sampleAt*7.65 + float2(broad*2.,broad*.43) + .18*u;
            float lod=dist*footprint*72.;
            float puff=shade(at,lod);
            float2 fineCoord=q*1640.+twist*12.7+at*1.17;
            float ruffle=lerp(n(fineCoord),.5,smoothstep(.19,.84,lod*24.));
            float closeDetail=1.-smoothstep(0.,.037,h);
            float flicker=n(fineCoord*5.4+float2(puff,broad)*3.);
            float cover=.56*broad+.36*puff+.08*ruffle
                       +(.066*(ruffle-.5)+.10*(flicker-.5))*closeDetail;
            float2 localP=turn(dir*dist*558.,.872)+float2(.65,-1.43)+drift*17.;
            float filterWidth=dist*footprint*558./max(down,.035);
            float fog=shade(localP,filterWidth);
            float vapour=lerp(shade(localP*5.2+fog*1.45+.66*u,filterWidth*5.2),.5,smoothstep(.24,.75,filterWidth*5.2));
            float fineShade=lerp(n(localP*19.+vapour*2.7),.5,smoothstep(.24,.75,filterWidth*19.));
            float layer=smoothstep(3.27,4.47,t);
            cover=lerp(cover,.58*fog+.32*vapour+.10*fineShade+.047,layer);
            float density=smoothstep(.437,.69,cover-.16*abs(u-.51));
            density*=smoothstep(-.000085,.00027,h-height);
            float direct=n(at+sun.xz*.21);
            float phase=saturate(.51+(puff-direct)*2.16+(ruffle-.53)*.52
                                +.27*(flicker-.5)*closeDetail);
            phase=lerp(phase,saturate(.5+.24*(vapour-.55)+.34*(fineShade-.53)+
                        1.98*(fog-n(localP+sun.xz*.23))),layer);
            float weight=trans*density*.67;
            cloud+=weight*lerp(low,high,(.145+.85*phase)*(1.-.61*u));
            trans-=weight;
        }
        return sea*trans+cloud;
    }

    // Geometric waves and narrow capillaries share an analytic normal.
    float3 waves(float2 seaAt,float3 eye,float3 sun,float t,float foot,float h)
    {
        float horizonScale=1.+.000127/max(h,.00000046);
        float2 p=seaAt*14750.*horizonScale+float2(17.,21.);
        foot*=horizonScale;
        float2 motion=(t-6.)*float2(.102,-.115);
        float3 swell=slope(p*.63+motion);
        float2 q=turn(p,-.39)+swell.x*.47;
        float3 crest=slope(q*float2(1.8,3.2)-motion*2.);
        float3 cap=slope(q*float2(6.4,15.3)+motion*3.8+crest.x*.31);
        float3 rain=slope(q*float2(23.1,59.1)-motion*8.+cap.x*.53);
        float2 N=.12*swell.yz+turn(crest.yz*float2(.091,.14),.39);
        N+=turn(cap.yz*float2(.041,.072),.39)*(1.-smoothstep(.16,.93,foot*15.));
        N+=turn(rain.yz*float2(.021,.044),.39)*(1.-smoothstep(.16,.93,foot*55.));
        float3 nrm=normalize(float3(N.x,1.,N.y));
        float water=saturate(.29+.41*swell.x+.53*crest.x-.13*cap.x);
        float fres=pow(1.-saturate(dot(nrm,eye)),4.);
        float3 refl=reflect(-eye,nrm);
        float g=length(sun-refl);
        float3 ocean=lerp(float3(.003,.038,.102),float3(.012,.35,.36),water*.82);
        ocean*=.59+.54*dot(nrm,sun)+.29*water;
        float haze=exp2(-2.85*abs(refl.x-sun.x))*.93;
        float3 iridescence=lerp(float3(.27,.4,.74),float3(1.32,.623,.32),haze);
        ocean=lerp(ocean,iridescence,fres*.81);
        ocean+=float3(1.,.63,.29)*haze*exp2(-abs(g)*5.7);
        ocean+=float3(1.,.76,.41)*(16.*exp2(-g*g*276.)+2.5*exp2(-g*g*46.));
        float film=.57*crest.x+.31*cap.x+.12*rain.x;
        float l=smoothstep(.69,.89,film)+.25*exp2(-68.*abs(film-.74));
        ocean+=float3(.42,.88,1.)*l*l;
        return ocean;
    }

    float3 orbital(float2 p,float t,float du)
    {
        // Rigid lens at an exponentially decreasing altitude. The pitch
        // references the actual tangent to the same sphere as the ocean.
        float h=.86*exp(-t*(.38+.068*t+.018*t*t));
        float horizon=atan(sqrt(h*(2.+h)));
        float dawn=smoothstep(3.75,5.65,t);
        float dive=smoothstep(4.94,6.98,t);
        float pitch=horizon+.134-.164*smoothstep(.35,4.98,t)+.484*dive;
        float roll=.138-.239*smoothstep(.1,5.17,t)+.091*dive;
        float2 q=turn(p,roll)/.641;
        float3 rd=normalize(float3(q.x,q.y*cos(pitch)-sin(pitch),q.y*sin(pitch)+cos(pitch)));
        float edge=horizon+asin(clamp(rd.y,-1.,1.));
        float sunDrop=horizon+.042-.053*dawn-.009*smoothstep(.0,.64,t)-.041*smoothstep(4.82,5.65,t);
        float azimuth=.236+.084*smoothstep(.5,4.8,t)-.23*dive;
        float3 sun=float3(sin(azimuth)*cos(sunDrop),-sin(sunDrop),cos(azimuth)*cos(sunDrop));
        float separation=length(rd-sun);
        float starRise=smoothstep(3.96,4.91,t);
        float closeSun=exp2(-9.7*separation);
        float twilight=smoothstep(2.9,6.,t);
        float3 gold=float3(1.,.381,.092);
        float3 pearl=float3(1.,.811,.551);
        float3 rim=lerp(float3(.029,.38,1.14),float3(1.33,.431,.108),saturate(1.23*closeSun+.24*dawn));
        float width=.004+twilight*.023;
        float3 col=0.;
        float2 drift=float2(-.016,.027)*t + float2(.04,.063);
        [branch] if(edge>0.){
            col=space(p+float2(.009,.006)*t+float2(.021,-.041)*smoothstep(3.98,5.56,t),t);
            float lit=(.057+.56*dawn)*exp2(-edge*2.95);
            col*=1.-.96*smoothstep(4.05,5.72,t);
            col=lerp(col,float3(.18,.13,.31)+float3(.49,.145,.114)*closeSun,
                     lit*smoothstep(1.24,4.95,t));
            col+=rim*(.169*exp2(-edge/(width*5.))+.57*exp2(-edge/width));
            col+=float3(.49,.78,1.)*.63*exp2(-edge/(.0017+.002*twilight));
            col+=pearl*8.*(1.-smoothstep(.0195,.0215,separation));
            col+=gold*closeSun*(.07+.45*dawn);
            col+=pearl*5.*exp2(-separation*51.);
        }else{
            float dist=hit(h,0.,-rd.y);
            float3 normal=normalize(float3(0.,1.+h,0.)+dist*rd);
            float s=saturate(dot(normal,sun)*2.8+.18);
            float grazing=1.-saturate(dot(-rd,normal));
            float3 water=archipelago(normal.xz+drift,s,t);
            float glitter=n(normal.xz*37.3+drift);
            float refl=length(reflect(rd,normal)-sun);
            water+=gold*(.064+1.71*dawn)*(.62+.54*glitter)*exp2(-7.6*refl);
            water+=pearl*3.75*smoothstep(.23,.84,glitter)*dawn*exp2(-27.*refl);
            if(t>4.68){
                float3 surface=waves(normal.xz,-rd,sun,t,dist*14750.*du,h);
                water=lerp(water,surface,smoothstep(4.68,6.41,t));
            }
            float3 nearAir=rim*(.37+.3*twilight)+pearl*(.18+1.37*dawn)*closeSun;
            col=water;
            if(h>.000515){
                col=deck(water,rd.xz,-rd.y,h,sun,s,drift,closeSun,t,du);
            }
            // Atmospheric optical depth increases towards the tangent.
            col=lerp(col,nearAir,saturate(pow(grazing,4.)*.68+exp2(edge/(width*1.6))*.37));
            float haze=.32*exp2(-abs(t-5.42)*4.6);
            col=lerp(col,float3(.54,.45,.51)+pearl*closeSun,haze*(.62+glitter*.41));
            col+=rim*exp2(edge/.005)*.54;
            col+=float3(.45,.67,.89)*exp2(edge/.0017)*.31;
        }
        // Solar scattering sits in front of both surface and sky. At the
        // point of first light the glint is tangent to the curved horizon.
        float3 camSun=float3(sun.x,sun.y*cos(pitch)+sun.z*sin(pitch),
                                   sun.z*cos(pitch)-sun.y*sin(pitch));
        float2 gap=p-turn(camSun.xy/max(camSun.z,.001)*.641,-roll);
        float glint=exp2(-8.5*abs(t-4.82))+.36*exp2(-11.*abs(t-.27));
        col+=gold*(.24+.65*glint)*closeSun;
        col+=pearl*(.24+.53*starRise+glint)*exp2(-separation*29.);
        float streak=(exp2(-abs(gap.y)*557.)+.23*exp2(-abs(gap.y)*103.))*exp2(-abs(gap.x)*6.);
        col+=float3(1.,.577,.235)*streak*(.04*starRise+2.72*glint);
        col+=pearl*(1.-smoothstep(.0,.053,length(gap)))*glint*1.77;
        return col;
    }

    // Perspective, deformation and forward scattering through the splash.
    float3 bubble(float2 z,float soft,float phase)
    {
        float d=length(z);
        float2 h=z/max(.001,d);
        float outer=exp2(-abs(d-1.)/(soft+.022));
        float spec=saturate(.4+.6*dot(h,float2(-.46,.88)));
        float highlight=exp2(-length(z-float2(-.359,.685))/(soft+.069));
        float light=exp2(-length(z-float2(.214,-.839))/(soft+.114));
        float3 shimmer=.61+.39*cos(float3(.4,2.3,3.8)+d*8.+phase);
        return float3(.092,.73,1.)*exp2(-d*3.)*.22+
               (outer*(.19+.58*spec)*(.42+shimmer*.58)+highlight*2.9+light*.9)*float3(.51,.86,.92);
    }

    float3 below(float2 p,float t)
    {
        float age=max(0.,t-7.10);
        float plunge=1.-exp(-2.7*age);
        float sun=exp2(-3.4*age);
        float y=max(.0,.346-p.y);
        float2 u=float2((p.x-.089)/(.72-p.y),.051*t);
        float shafts=.68*mist(u*4.1)+.32*mist(u*13.1+.37);
        float rays=pow(saturate(shafts),3.)*exp2(-y*5.04);
        float3 dark=lerp(float3(.007,.116,.156),float3(.001,.008,.031),plunge);
        float3 col=dark+float3(.098,.93,1.32)*rays*(4.43-3.84*plunge);
        float2 sw=turn(p*float2(3.1,6.4),.09)+float2(.27,.117*t);
        float a=mist(sw);
        float b=mist(sw*4.3+a);
        float caustic=exp2(-23.*abs(.98-a-b));
        col+=float3(.035,.59,.742)*sun*(.27+.89*caustic+.54*b)*exp2(-y*3.1);
        col+=float3(1.,.83,.56)*sun*exp2(-length(float2(p.x-.098,y))*6.8);
        [unroll] for(int j=0;j<4;++j){
            float z=float(j);
            float2 at=turn(p*(7.6+11.5*z)*exp2(-plunge*(1.43+z*.45)),.734*z+.13);
            at+=float2(z*.63,-age*(1.07+.88*z)-2.7*plunge);
            float4 rnd=cells(floor(at)+z*5.5);
            float2 offset=frac(at)-.5+.46*(rnd.xy-.5);
            float radius=.027+.083*rnd.z*rnd.z;
            offset.x+=.033*sin(age*5.7+rnd.w*21.);
            offset.y*=1.+.16*cos(age*12.+rnd.y*13.);
            col+=bubble(offset/radius,.046+.105*abs(z-1.87),rnd.y*12.)*
                (.85*smoothstep(.19,.95,rnd.w))*(1.-smoothstep(.23,1.57,age))*
                (1.-smoothstep(.14,.237,length(offset)));
            col+=float3(.35,.87,.96)*stars(at*2.15,.24,.115+.076*z)*(.052-.008*z);
        }
        float focus=smoothstep(7.49,8.88,t);
        float dilate=smoothstep(8.12,9.78,t);
        float2 q=p-float2(.017*sin(t*2.6),-.041)*(1.-focus);
        float r=.016+.117*dilate;
        q.y*=1.+.041*sin(5.7*age);
        float d=length(q);
        float3 glyph=bubble(q/r,.029,age*3.)*.69;
        glyph+=float3(.021,.75,1.)*(.33*exp2(-d/r*1.54)+2.2*exp2(-d/r*6.51));
        glyph+=float3(.21,1.,1.)*(1.-smoothstep(.033,.115,d/r));
        col+=glyph*focus;
        return col;
    }

    float3 evaluate(float2 p,float t,float du)
    {
        float3 col=0.;
        [branch] if(t<7.52){
            col=orbital(p,t,du);
        }
        [branch] if(t>6.94){
            float2 wave=turn(p,.12)+float2(t*.093,-t*.41);
            float a=mist(wave*3.2);
            float b=mist(wave*12.47+.43*a);
            float edge=p.y-2.07*(t-7.23)+.092*(a-.5)+.039*(b-.5);
            float lens=exp2(-abs(edge)*67.);
            float3 scatter=below(p+lens*.041*(float2(b,a)-.5),t);
            col=lerp(scatter,col,smoothstep(-.011,.008,edge));
            col+=float3(.58,.87,.88)*lens*(.31+.77*b);
        }
        return max(float3(0.,0.,0.),col*(1.-.26*smoothstep(.09,.59,length(p))));
    }
};
FFirstTide scene;
float pixel=.00075;
#if defined(PIXELSHADER) && PIXELSHADER
    pixel=clamp(length(ddx(SurfaceUV.xy)),.0002,.002);
#endif
return scene.evaluate((SurfaceUV.xy-.5)*float2(1.,-1.),SimSeconds,pixel);
"""


def build():
    name = "M_Orbit"
    folder = FOLDER + "/" + name
    if not ASSETS.does_directory_exist(FOLDER):
        ASSETS.make_directory(FOLDER)
    if ASSETS.does_asset_exist(folder):
        ue.log("LUMEN_ORBIT_OK retained " + folder)
        return
    asset = ue.AssetToolsHelpers.get_asset_tools().create_asset(
        name, FOLDER, ue.Material, ue.MaterialFactoryNew())
    if not asset:
        raise RuntimeError("Could not create " + folder)
    asset.set_editor_property("two_sided", True)
    asset.set_editor_property("blend_mode", ue.BlendMode.BLEND_TRANSLUCENT)
    asset.set_editor_property("shading_model", ue.MaterialShadingModel.MSM_UNLIT)
    surface = Surface(asset)
    surface.shader("EMISSIVE_COLOR", "First Tide optical descent", ("SurfaceUV","SimSeconds"), ORBIT)
    surface.shader("OPACITY", "Through the membrane", ("SimSeconds",),
                   "return 1.-smoothstep(8.58,9.90,SimSeconds);")
    problems = LIB.recompile_material(asset)
    if problems:
        raise RuntimeError(folder + " shader compiler errors: " + str(list(problems)))
    if not ASSETS.save_loaded_asset(asset, False):
        raise RuntimeError("Unable to save " + folder)
    ue.log("LUMEN_ORBIT_OK saved " + folder)


if __name__ == "__main__":
    build()
