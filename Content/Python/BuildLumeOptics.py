"""Rebuildable water column and high clouds for 4.1. Existing materials are kept."""
import os, sys
import unreal as ue
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from BuildLumeMaterials import Surface, ASSETS, FOLDER, LIB

field = """
    struct OceanField {
        float rnd(float2 p) {
            float3 x=frac(p.xyx*float3(.1031,.1030,.0973));
            x+=dot(x,x.yzx+33.33);
            return frac((x.x+x.y)*x.z);
        }
        float n(float2 p) {
            float2 k=floor(p), q=frac(p);
            q=q*q*(3.-2.*q);
            return lerp(lerp(rnd(k),rnd(k+float2(1,0)),q.x),
                        lerp(rnd(k+float2(0,1)),rnd(k+1.),q.x),q.y);
        }
        float fbm(float2 p) {
            float2x2 r=float2x2(.80,.60,-.60,.80);
            float v=.51*n(p);
            p=mul(r,p)*2.03+39.6; v+=.26*n(p);
            p=mul(r,p)*2.09+11.3; v+=.135*n(p);
            return v+.08*n(mul(r,p)*2.17);
        }
        float motes(float2 cell,float depth,float t) {
            float id=rnd(floor(cell));
            float2 dx=frac(cell)-.5-.25*sin(id*float2(36.5,19.3)+t*float2(.29,.14));
            float rr=dot(dx,dx);
            float spot=lerp(.00013,.0028,depth);
            float g=exp(-rr/spot);
            float dim=pow(id,5.)*(.54+.46*sin(id*24.+t*.41));
            return dim*(.19*exp(-rr/(spot*6.))+g*(1.+.28*sin(4.*rr/spot)));
        }
    };
    OceanField w;
"""

def water_column(m):
    m.shader("EMISSIVE_COLOR","Attenuation and shafts",("Site","SimSeconds","ViewRay","Viewport"),field+"""
        float t=SimSeconds;
        float2 uv=Viewport.xy;
        float2 p=Site.xy*.001;
        float2 slope=ViewRay.xy/max(.24,ViewRay.z);
        float2 swirl=float2(w.n(p*1.6+t*.019),w.n(p.yx*1.9-t*.021));
        float2 q=p+swirl*.23;
        float ridge=w.fbm(q*.64);
        float basin=w.fbm(q*1.87+ridge);
        float veil=smoothstep(.26,.83,.54*ridge+.46*basin);
        float3 sea=lerp(float3(.001,.008,.028),float3(.008,.089,.14),veil);
        float lace=w.fbm(q*5.+float2(3.*basin,1.67*ridge));
        sea+=float3(.029,.012,.061)*pow(saturate(1.-3.6*abs(lace-.62)),3.)*basin;
        sea+=float3(.012,.092,.088)*smoothstep(.49,.77,lace)*veil;
        // Caustic folds on the floor. Two moving wave trains focus light
        // into connected ridges. Distant highlights disappear gradually.
        float2 s=q*7.3+float2(t*.044,-t*.071);
        float2 r=float2(w.n(s+swirl),w.n(s.yx*1.3-.43*swirl));
        float fold=abs(w.n(s*1.08+1.1*r)-w.n(s.yx*1.47+.47*r));
        float filament=1.-smoothstep(.005,.084,fold);
        float resolve=1.;
        #if defined(PIXELSHADER) && PIXELSHADER
        resolve=1.-smoothstep(.021,.125,length(fwidth(s)));
        #endif
        sea+=float3(.013,.13,.155)*filament*filament*veil*lace*resolve;
        // Three samples along the sightline. The suspended particles stay
        // in world space as the camera banks through the illuminated water.
        float2 a=p+.105*slope, b=p+.34*slope, c=p+.505*slope;
        float shaft=0.;
        [unroll]for(int i=0;i<3;i++) {
            float2 at=p+slope*(.08+.20*i)+float2(.104,-.062)*i;
            float2 d=float2(.71*at.x-.7*at.y,.7*at.x+.71*at.y);
            float v=w.n(d*float2(6.2,.48)+float2(.05*t,0.)+.12*swirl);
            shaft+=v*v*(.35+.65*w.n(d*float2(24.,1.5)+t*.077))/3.;
        }
        float light=pow(saturate(1.-.83*uv.y),2.);
        float broad=exp(-2.75*dot(uv-float2(.27,-.12),uv-float2(.27,-.12)));
        float blue=light*(.37+.63*broad);
        sea=sea*float3(.81,.69,.76)+float3(.004,.012,.021);
        sea+=float3(.018,.17,.245)*blue*(.44+shaft*3.3);
        sea+=float3(.021,.117,.127)*shaft*(.47+.53*veil);
        float dust=w.motes(a*10.+float2(.02,-.041)*t,.12,t)*.32+
                   w.motes(b*6.2+float2(.04,-.025)*t,.0,t)*.71+
                   w.motes(c*3.75+float2(-.018,.027)*t,.74,t)*.096;
        sea+=float3(.43,.90,1.)*dust*(.58+.69*blue)*resolve;
        return sea;
    """)
    m.shader("OPACITY","Surfacing",("SimSeconds",),"return 1.-smoothstep(156.,172.,SimSeconds);")

def banks(m):
    m.shader("EMISSIVE_COLOR","Sunlit vapour",("ViewRay","SkyPower","Squall","Corona","SimSeconds"),field+"""
        float3 ray=-ViewRay.xyz;
        float lit=pow(saturate(dot(ray,normalize(float3(.94,.29,.135)))),9.);
        float h=saturate(ray.z*5.);
        float3 dusk=lerp(float3(.042,.065,.15),float3(.16,.25,.39),lit);
        float3 dawn=lerp(float3(.18,.084,.171),float3(.67,.244,.126),lit);
        dawn+=float3(.27,.106,.018)*(1.-h);
        float2 lane=ray.xy/(.32+max(.0,ray.z))*float2(5.6,3.8);
        float2 wind=SimSeconds*float2(.015,-.007);
        float weight=w.fbm(lane+wind);
        float detail=w.fbm(lane*3.35+1.52*weight+.85*wind);
        float edge=smoothstep(.32,.74,weight*.54+detail*.46);
        float glow=pow(saturate(dot(ray,normalize(float3(.760,.649,.202)))),36.);
        float3 rain=lerp(float3(.145,.183,.237),float3(.019,.027,.08),edge);
        rain+=float3(.42,.19,.087)*(1.-h)*lit;
        rain+=float3(1.08,1.28,2.4)*glow*Corona*(1.04-.74*edge);
        return lerp(lerp(dusk,dawn,SkyPower),rain,Squall);
    """)
    m.shader("OPACITY","Wind shear",("ViewRay","SimSeconds","Squall"),field+"""
        float3 r=-ViewRay.xyz;
        float band=smoothstep(.017,.115,r.z)*(1.-smoothstep(.30,.72,r.z));
        float2 st=r.xy/(r.z+.36)*float2(6.7,3.9);
        float2 drift=float2(.007,-.005)*SimSeconds;
        float f=w.fbm(st+drift);
        float rag=w.fbm(st*3.76+f*1.5+drift*2.);
        float cover=smoothstep(.41,.67,f*.71+rag*.29);
        float hole=smoothstep(.988,.9997,dot(r,normalize(float3(.94,.29,.135))));
        float calm=.46*band*cover*(1.-.89*hole);
        float storm=smoothstep(.0,.061,r.z)*(.72+.27*cover);
        return lerp(calm,storm,Squall);
    """)

def build():
    for name,init in (("M_Current",water_column),("M_Stratus",banks)):
        if ASSETS.does_asset_exist(FOLDER+"/"+name):
            continue
        mat=ue.AssetToolsHelpers.get_asset_tools().create_asset(name,FOLDER,ue.Material,ue.MaterialFactoryNew())
        mat.set_editor_property("two_sided",True)
        mat.set_editor_property("blend_mode",ue.BlendMode.BLEND_TRANSLUCENT)
        mat.set_editor_property("shading_model",ue.MaterialShadingModel.MSM_UNLIT)
        init(Surface(mat))
        err=LIB.recompile_material(mat)
        if err or not ASSETS.save_loaded_asset(mat,False):
            raise RuntimeError(str(err))
    ue.log("LUMEN_OPTICS_OK")

if __name__=="__main__":
    build()
