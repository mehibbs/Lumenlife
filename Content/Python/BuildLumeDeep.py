"""Generate one procedural material for the strata below the living shoal."""
import os, sys
import unreal as ue
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from BuildLumeMaterials import Surface, ASSETS, FOLDER, LIB

def deep(m):
    m.shader("EMISSIVE_COLOR", "The bathyal garden", ("Site", "SimSeconds"), """
        struct LumeWaterMath
        {
            float hash(float2 p) {
                float3 x=frac(p.xyx*float3(.1031,.1030,.0973));
                x+=dot(x,x.yzx+33.33);
                return frac((x.x+x.y)*x.z);
            }
            float noise(float2 p) {
                float2 k=floor(p), q=frac(p);
                q=q*q*(3.-2.*q);
                return lerp(lerp(hash(k),hash(k+float2(1,0)),q.x),
                            lerp(hash(k+float2(0,1)),hash(k+1.),q.x),q.y);
            }
            float fbm(float2 p) {
                float2x2 r=float2x2(.80,.60,-.60,.80);
                float n=.51*noise(p);
                p=mul(r,p)*2.03+39.6;
                n+=.26*noise(p);
                p=mul(r,p)*2.09+11.3;
                n+=.135*noise(p);
                return n+.08*noise(mul(r,p)*2.17);
            }
        };
        LumeWaterMath w;
        float t=SimSeconds;
        float2 p=Site.xy*.001;
        float2 delta=float2(w.noise(p*1.7 + t*.032), w.noise(1.7*p.yx-t*.018));
        float2 q=p+delta*.25;
        float ridge=w.fbm(q*.54);
        float basin=w.fbm(q*1.89+.85*ridge);
        float lace=w.fbm(p*7.+float2(4.*basin,2.2*ridge));
        float veil=smoothstep(.28,.82,ridge*.6+basin*.4);
        float3 sea=lerp(float3(.002,.005,.024),float3(.009,.078,.154),veil);
        float2 d=float2(.70*q.x-.71*q.y,.71*q.x+.70*q.y);
        float folds=.32+.68*w.noise(float2(d.x*9.+t*.09,d.y*.38)+delta*.28);
        float shafts=pow(folds,3.)*(.35+.65*w.noise(float2(39.*d.x+t*.27,d.y)));
        sea+=float3(.008,.10,.12)*shafts*(.4+.65*veil);
        float2 s=q*11.7+float2(t*.13,-t*.19);
        float edge=abs(w.noise(s+.8*delta+basin*2.)-w.noise(s.yx*1.28-.25*delta));
        float light=1.-smoothstep(.008,.069,edge);
        float silica=pow(saturate(1.-3.8*abs(lace-.61)),4.);
        sea+=float3(.055,.017,.113)*silica*basin;
        sea+=float3(.008,.097,.135)*light*light*veil*lace;
        sea+=float3(.019,.154,.113)*smoothstep(.55,.77,lace)*veil;
        // Irregular fields of stationary points on the distant bed.
        float2 cell=p*12.;
        float dots=w.hash(floor(cell));
        float2 dx=frac(cell)-.25-.5*frac(dots*float2(3.94,8.23));
        float size2=dot(dx,dx);
        float gain=smoothstep(.91,.985,dots)*(.55+.45*sin(t*.71+dots*51.));
        sea+=float3(.33,.78,1.)*gain*(.28*exp(-size2*215.)+.80*exp(-size2*6810.));
        return sea;
    """)
    m.shader("OPACITY","Tide",("SimSeconds",),"return 1.-smoothstep(156.,172.,SimSeconds);")

def build():
    if not ASSETS.does_directory_exist(FOLDER):
        ASSETS.make_directory(FOLDER)
    name="M_Deep"
    if not ASSETS.does_asset_exist(FOLDER+"/"+name):
        mat=ue.AssetToolsHelpers.get_asset_tools().create_asset(name,FOLDER,ue.Material,ue.MaterialFactoryNew())
        mat.set_editor_property("two_sided",True)
        mat.set_editor_property("blend_mode",ue.BlendMode.BLEND_TRANSLUCENT)
        mat.set_editor_property("shading_model",ue.MaterialShadingModel.MSM_UNLIT)
        deep(Surface(mat))
        err=LIB.recompile_material(mat)
        if err or not ASSETS.save_loaded_asset(mat,False):
            raise RuntimeError(str(err))
    ue.log("LUMEN_DEEP_OK")

if __name__=="__main__":
    build()
