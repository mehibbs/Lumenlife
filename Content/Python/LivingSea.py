"""Living Light. Distances in cm, animation in viewed simulation seconds."""
import unreal as ue
from BuildLumeMaterials import LIB
from BuildLumeOptics import field

# Crossing wave families concentrate light at the same places on the
# animal and in the water. This phase survives pausing and discontinuous seeks.
caustics = """
    float2 ca = Site.xy * .008 + float2(.094,-.047)*SimSeconds;
    float2 cb = ca + .41*sin(ca.yx*1.74 + float2(1.2,-.3)*SimSeconds*.21);
    float2 cc = float2(.79*cb.x+.61*cb.y,.79*cb.y-.61*cb.x);
    float3 cd = sin(float3(cb.x*2.3+cc.y,cc.x*2.63,cb.y*2.91-cc.x*.34)
                    + float3(.39,-.48,.27)*SimSeconds);
    float cf = abs(cd.x+.66*cd.y+.58*cd.z);
    float sunlight = (.55*exp2(-4.8*cf) + .45*exp2(-24.*cf))
                   * (1.-smoothstep(155.,175.,SimSeconds));
"""

def current(m):
    # Integrate a few slices along the viewing ray. The light source is wide
    # enough for the bell to travel out of a bright shaft into a dark pocket.
    m.shader("EMISSIVE_COLOR", "Sun through the thermocline",
             ("Site", "Viewport", "SimSeconds", "ViewRay", "SkyPower"), field + caustics + """
        float2 uv = Viewport.xy;
        float2 p = Site.xy*.001;
        float t = SimSeconds;
        float2 ray = ViewRay.xy/max(.23,ViewRay.z);
        float2 drift = float2(.022,-.012)*t;
        float2 curl = float2(w.n(p*2.+drift),w.n(p.yx*2.3-drift));
        float shelf = w.fbm(p*2.+.92*curl);
        float reef = smoothstep(.35,.76,shelf+.16*w.n(p*23.));
        float ridge = abs(w.n(p*9.+.82*curl)-w.n(p.yx*13.-curl));
        float2 cone = uv-float2(.18,-.10);
        float top = exp2(-5.4*dot(cone,cone));
        float2 beam = float2((uv.x-.21*uv.y)*2.4,uv.y*.44);
        float tilt = .56*w.n(p*.55+drift);
        float shafts = 0.;
        [unroll] for(int i=0;i<3;i++){
            float2 z = p+ray*(.084+.194*i);
            float2 q = beam + .18*z + float2(tilt,.18*curl.y)+drift*.4;
            float l = w.n(q*float2(7.4,1.)+.04*curl);
            float u = w.n(q*float2(39.,2.45)-drift);
            shafts += l*l*(.36+.97*u*u);
        }
        float atten = .13+.87*SkyPower;
        float3 sea = lerp(float3(.0017,.008,.026),float3(.003,.055,.082),reef);
        sea += float3(.008,.062,.057)*reef*exp2(-11.*ridge);
        sea += float3(.009,.068,.115)*sunlight*(.16+.64*reef);
        float3 rays = float3(.011,.165,.285)*top*(.43+1.04*shafts);
        rays += float3(.17,.32,.29)*top*top*sunlight*1.82;
        float2 lip = float2(uv.x*17.,uv.y*61.)+.66*curl.xy+drift;
        float ripple = abs(w.n(lip)-w.n(lip.yx*1.71));
        float surface = exp2(-19.*uv.y)*(.44+.56*shafts);
        rays += surface*(float3(.032,.19,.29)+float3(.73,.96,.93)*exp2(-23.*ripple));
        float grit = w.motes((p+.115*ray)*27.+.82*drift,.10,t)*1.12+
                     w.motes((p+.32*ray)*15.2-drift,.31,t)*.89+
                     w.motes((p+.50*ray)*7.5+drift*1.2,.62,t)*.27;
        return sea*(.39+.61*atten)+rays*atten+float3(.42,.81,.92)*grit*(.84+top);
    """)
    m.shader("OPACITY", "Emergence", ("SimSeconds",),
             "return 1.-smoothstep(156.,172.,SimSeconds);")


# The moving shelf uses a stable local height for sediment, but absolute
# height for tide and rain. Band-limit the fracturing and pores independently.
rock = field + """
    float h = Site.z-BedCentre.z;
    float2 p = Site.xy + float2(.17,-.13)*h;
    float2 r = float2(.885*p.x-.465*p.y,.465*p.x+.885*p.y);
    float pix = 24.;
    #if defined(PIXELSHADER) && PIXELSHADER
        pix=max(.03,length(fwidth(r)));
    #endif
    float nearMask = 1.-smoothstep(.95,4.2,pix);
    float midMask = 1.-smoothstep(6.,24.,pix);
    float mountains = 1.-smoothstep(.09,.155,Coverage);
    float bed = w.n(r*float2(.0026,.0067));
    float fault = w.n(.017*r + bed*1.7);
    float2 bent = r + float2(4.8,7.1)*fault + bed*7.;
    float chips = w.n(bent*float2(.092,.138));
    float pores = w.n(p*.331+chips*.21);
    float grit = w.n(r.yx*.73+fault);
    float sheet = h*.017 + r.y*.004 + .51*fault + .096*chips;
    float seam = abs(frac(sheet)-.5);
    float mark = (1.-smoothstep(.007,.09,seam))*midMask;
    float ice = smoothstep(.60,.88,chips*.57+pores*.43);
    float trail = 22.*(chips-.5)+41.*(fault-.5);
    float damp = 1.-smoothstep(1.,53.,Site.z + trail);
    float wet = saturate(damp + Squall*(.27+.57*fault))*(1.-mountains);
    float micro = nearMask*(pores-.5 + .52*(grit-.5));
    float layer = (chips-.5)*midMask + .70*(fault-.5);
"""

def stone(m, mineral_finish=""):
    inputs = ("Site","BedCentre","Squall","Dye","Coverage")
    m.shader("BASE_COLOR", "Riven basalt, copper and salt", inputs, rock + """
        float lichen = smoothstep(.38,.60,Coverage)*smoothstep(.48,.86,bed+.55*layer);
        float3 silicate = lerp(float3(.096,.073,.082),Dye.rgb,.82);
        float3 mineral = lerp(silicate, float3(.049,.156,.118), .67*lichen);
        mineral *= saturate(.57+.32*layer+.40*micro+.12*(bed-.5))*2.;
        mineral += float3(.092,.071,.052)*mark*(.18+.82*chips);
        mineral += float3(.18,.155,.10)*ice*nearMask;
        """ + mineral_finish + """return saturate(mineral*(1.-.27*wet));
    """)
    m.shader("NORMAL", "Flakes, ledges and grains", inputs, rock + """
        // Derive stable normals from the grain in rock space. Screen
        // gradients across triangles caused blocks in wet highlights.
        float2 slope = (float2(chips,w.n(bent.yx*.104))-.5)*midMask*.42;
        slope += (float2(pores,grit)-.5)*nearMask*.38;
        slope += float2(.026,-.092)*mark;
        return normalize(float3(-slope*lerp(1.,.79,wet),1.));
    """)
    m.shader("ROUGHNESS","Patchy wet film",inputs,rock+"""
        float dry=.69-.17*Coverage+.08*layer+.14*micro;
        return lerp(clamp(lerp(dry,.26+.17*chips+.075*micro,wet),.235,.89),.87,mountains);
    """)
    m.shader("EMISSIVE_COLOR","Low growth and submerged shelf",inputs+("SkyPower","SimSeconds"),rock+"""
        float velvet=smoothstep(.36,.61,Coverage)*smoothstep(.57,.84,bed+.52*layer+.43*micro);
        float under=smoothstep(-160.,-27.,Site.z)*(1.-smoothstep(-13.,2.,Site.z));
        float2 d=bent*.031+float2(.22,-.34)*SimSeconds;
        float v=abs(w.n(d)-w.n(d.yx*1.36+2.));
        float3 ambient = Dye.rgb*(.134+.043*layer+.068*micro);
        return ambient + float3(.014,.038,.033)*velvet*(.34+.67*chips)
             + under*SkyPower*float3(.076,.181,.149)*exp2(-25.*v)*midMask;
    """)
    m.shader("SPECULAR","Distant rock",("Coverage",),"return lerp(.085,.32,smoothstep(.09,.17,Coverage));")


def bloom(m):
    m.shader("BASE_COLOR","Leaf tissue",("SurfaceUV","Dye","Rim"),"""
        float2 q=SurfaceUV.xy;
        float side=abs(q.x-.5);
        float rib=exp2(-38.*side);
        float grain=.5+.5*cos(52.*q.y-15.*side);
        return saturate(Dye.rgb*(.68+.39*q.y+.14*grain+.21*Rim)+float3(.063,.084,.052)*rib);
    """)
    m.shader("EMISSIVE_COLOR","Leaf transmission",("Dye","Rim"),"return Dye.rgb*(.077+.25*Rim);")
    m.value("ROUGHNESS",.382)
    m.value("SPECULAR",.39)

# The foam has a broken front and a separate wake mask. Its physical
# boundary follows the same signed depth as the moving water geometry.
wash = field + """
    float2 p=Site.xy;
    float t=SimSeconds;
    float depth=max(0.,SurfaceUV.x);
    float2 wind=p*float2(.013,.021)+float2(-.38,.26)*t;
    float2 wav=sin(wind+sin(wind.yx*.86));
    float breaking=w.n(p*.025 + .47*wav);
    float swash=depth-2.-(6.+8.*Squall)*breaking-3.4*wav.x;
    float2 flow=p*.083+.86*wav+.47*sin(wind*2.4);
    float holes=abs(w.n(flow)-w.n(flow.yx*1.63+3.));
    float pixel=12.;
    #if defined(PIXELSHADER) && PIXELSHADER
        pixel=max(.01,length(fwidth(p)));
    #endif
    float resolved=1.-smoothstep(3.,21.,pixel);
    float lace=lerp(.21,exp2(-19.5*holes),resolved);
    float leading=exp2(-.34*abs(swash));
    float band=1.-smoothstep(-4.,17.+Squall*9.,swash);
    float wakes=saturate(SurfaceUV.y)*(.38+.62*resolved);
    float foam=saturate(leading*(.14+.68*breaking) + band*(.048+.89*lace) + wakes*(.27+.89*lace));
    float shallows=exp2(-.013*depth);
"""

def surface(m, clear, foam_finish="", reflected_light=""):
    inputs=("Site","SurfaceUV","SimSeconds","Squall")
    wash_layer = wash + foam_finish
    m.shader("NORMAL","Wind, capillary waves and undertow",inputs,"""
        float2 p=Site.xy;
        float t=SimSeconds;
        float pix=22.;
        #if defined(PIXELSHADER) && PIXELSHADER
            pix=length(fwidth(p));
        #endif
        float3 broad=sin(float3(.0074,.011,-.003)*p.x+float3(.004,-.008,.009)*p.y
                      +float3(-.86,.53,.74)*t);
        float2 q=p+14.*broad.xy+6.*broad.zz;
        float4 dx=float4(.017,-.048,.052,.124);
        float4 dy=float4(.033,.025,.082,-.054);
        float4 trains=cos(dx*q.x+dy*q.y+float4(-1.4,-2.13,-2.97,-3.7)*t);
        float4 energy=trains*float4(1.15,.63,.21,.13)*saturate(1.-pix*float4(.008,.014,.022,.032));
        float2 n=float2(dot(dx,energy),dot(dy,energy));
        q=p+3.4*trains.xy+1.6*broad.yz;
        float4 cap=cos(q.x*float4(.07,.121,-.269,.392)+q.y*float4(.18,-.142,.195,.122)
                        +t*float4(-4.75,5.8,-6.25,7.3)+1.6*trains.zwxy);
        cap*=saturate(1.-pix*float4(.036,.061,.10,.17));
        n+=float2(dot(cap,float4(.009,.013,-.012,.01)),dot(cap,float4(.022,-.015,.009,.003)));
        n*=(1.08+.33*broad.z+1.12*Squall+.62*SurfaceUV.y)*lerp(.46,1.,smoothstep(0.,65.,SurfaceUV.x));
        return normalize(float3(-n,1.));
    """)
    m.shader("ROUGHNESS","Smooth troughs, broken crests",inputs,wash_layer+"""
        return .155+.079*smoothstep(1.,24.,pixel)+.28*foam+.024*Squall;
    """)
    m.value("SPECULAR", .285)
    m.shader("BASE_COLOR","Mineral wash",inputs+("Dye","Rim"),wash_layer+"""
        float3 colour=lerp(Dye.rgb*float3(.52,.71,.86),float3(.073,.31,.266),shallows*.55);
        return saturate(lerp(colour*(1.-.48*Rim),float3(.59,.77,.74),foam));
    """)
    m.shader("EMISSIVE_COLOR","Light under the swash",inputs+("Dye","SkyPower","Rim"),wash_layer+"""
        float3 subsurface=Dye.rgb*float3(.11,.22,.29)+float3(.003,.011,.026);
        float2 q=wind*1.26+wav*.71;
        float focus=abs(sin(q.x-.67*wav.y)+.91*sin(q.y)+.61*sin(1.72*q.x+q.y));
        float shafts=exp2(-10.*focus)*resolved;
        float3 bed=float3(.044,.219,.182)*shallows*(.27+.62*breaking+.77*shafts);
        float3 fizz=float3(.42,.68,.63)*foam*(.29+.71*SkyPower);
        """ + reflected_light + """return (subsurface+bed)*(1.-.69*Rim)*TRANSMISSION+fizz*(.44+.47*breaking);
    """.replace("TRANSMISSION","1.27" if clear else "1."))
    if clear:
        m.shader("OPACITY","Coverage of sea foam",inputs,wash+"""
            return saturate(.49-.32*shallows+.82*foam+.1*wakes);
        """)


def water(m):
    surface(m, False)


def lagoon(m):
    surface(m, True)
    volume_output(m)


def volume_output(m):
    # UE coefficients are per cm. Extinguish warm wavelengths first.
    values=((.00039,.0022,.0062),(.023,.009,.0024),.06,(.85,1.09,1.25))
    sources=[]
    for index,value in enumerate(values):
        y=1070+index*144
        if isinstance(value,tuple):
            sources.append(m.node("Constant3Vector",-250,y,constant=ue.LinearColor(*value,1.)))
        else:
            sources.append(m.node("Constant",-250,y,r=value))
    # Setting a constant triggers an editor compile. Add the output after
    # all sources exist, so it never compiles with an unconnected volume.
    volume=m.node("SingleLayerWaterMaterialOutput", 35, 1090)
    names=LIB.get_material_expression_input_names(volume)
    if len(names)!=len(values):
        raise RuntimeError("Water volume inputs changed")
    for port,src in zip(names,sources):
        if not LIB.connect_material_expressions(src,"",volume,port):
            raise RuntimeError("Water input unavailable "+str(port))


def banks(m):
    # Two curved layers on the existing sky mesh. Offset samples into the
    # sun to light a narrow rim around the thicker banks.
    cloud=field+"""
        float3 ray=-ViewRay.xyz;
        float h=max(ray.z,.0);
        float2 uv=ray.xy/(h+.26)*float2(4.1,3.1)+float2(.011,-.005)*SimSeconds;
        float base=w.fbm(uv);
        float billows=w.fbm(uv*3.41+.93*base+SimSeconds*.003);
        float mass=.68*base+.32*billows;
        float cover=smoothstep(.34,.68,mass+.095*Squall);
        float sun=saturate(dot(ray,normalize(float3(.94,.29,.135))));
    """
    m.shader("EMISSIVE_COLOR","Sun on the storm front",
             ("ViewRay","SkyPower","Squall","Corona","SimSeconds"),cloud+"""
        float back=w.fbm(uv+float2(.23,.086));
        float silver=saturate(3.3*(base-back)+.51*(billows-.5));
        float lit=pow(sun,10.);
        float glow=pow(saturate(dot(ray,normalize(float3(.76,.649,.202)))),31.)*Corona;
        float3 dusk=lerp(float3(.043,.059,.116),float3(.19,.26,.39),lit);
        float3 clear=lerp(float3(.215,.127,.21),float3(.94,.37,.151),lit);
        clear+=float3(.29,.126,.058)*saturate(1.-5.*h);
        float3 over=lerp(float3(.20,.263,.335),float3(.014,.023,.061),cover);
        over+=lit*float3(.69,.24,.084)*saturate(1.-3.7*h);
        float3 col=lerp(lerp(dusk,clear,SkyPower),over,Squall);
        col+=silver*(.63+.37*billows)*lerp(float3(.115,.18,.265),float3(.58,.289,.124),lit)*(.18+.82*SkyPower);
        col+=float3(.95,1.24,2.23)*glow*(1.06-.65*cover);
        return col;
    """)
    m.shader("OPACITY","Rain curtains and openings",("ViewRay","Squall","SimSeconds"),cloud+"""
        float band=smoothstep(.004,.075,h)*(1.-smoothstep(.38,.76,h));
        float window=1.-.94*smoothstep(.986,.9998,sun);
        float front=smoothstep(.003,.074,h)*(.52+.47*cover)*(.71+.29*window);
        return lerp(.84*band*cover*window,front,Squall);
    """)
