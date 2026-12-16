"""Lume skin, eye and membrane materials for Living Light.

UV0 follows each body part. UV1 distinguishes the patches inside the existing
shared mesh batches. Its second coordinate carries a continuous anatomical cue.
A missing UV1 is a regular untagged surface, including fronds and their drops.
"""
from LivingSea import caustics


def _normal(m):
    # The unlit membrane and the iris both need the reflected sky direction.
    m.sources["FilmNormal"] = (m.node("PixelNormalWS", -1060, -400), "")


def skin(m):
    # UV1.x 0 for ordinary tissue, 1 for mantle, 2 for plate, 3 for pads.
    # UV1.y holds mantle thickness, plate relief, or the pad's wetness.
    m.shader("BASE_COLOR", "Pigment under nacre", ("Dye", "TissueUV", "SurfaceUV", "Rim"), """
        float2 uv = SurfaceUV.xy;
        float plate = saturate(1. - abs(TissueUV.x - 2.));
        float mantle = saturate(1. - abs(TissueUV.x - 1.));
        float depth = saturate(TissueUV.y);
        float a = 6.2831853*uv.x;
        float fold = sin(a*4. + uv.y*7. + sin(a*2. + 6.*uv.y));
        float q = uv.y + .017*fold + .007*sin(11.*a + 4.*uv.y);
        float fade = 0.;
        #if defined(PIXELSHADER) && PIXELSHADER
            fade = 1. - smoothstep(.004,.024, fwidth(q));
        #endif
        float lines = (.066*sin(q*183.) + .036*sin(q*416.+fold))*fade;
        float3 tint = lerp(Dye.rgb, sqrt(saturate(Dye.rgb)), .16 + Rim*.22);
        float3 opal = .92 + .08*cos(float3(5.1,6.3,7.7)*(q + .73*Rim) + fold);
        float3 shell = opal*(.74 + .23*depth + lines);
        float3 flesh = (.94 + .03*fold + .29*lines) * lerp(float3(1.08,.91,.88),1.,depth);
        return saturate(tint * lerp(lerp(.91, flesh, mantle),shell,plate));
    """)
    m.shader("ROUGHNESS", "Satin plate and damp sole", ("TissueUV", "SurfaceUV"), """
        float a = 6.2831853*SurfaceUV.x;
        float v = SurfaceUV.y;
        float grain = sin(31.*v + 1.35*sin(3.*a+v*7.));
        float coat = TissueUV.x < 1.5 ? .332 + .026*grain : .238 + .044*grain;
        if(TissueUV.x > 2.5) coat = lerp(.37,.156,saturate(TissueUV.y));
        return coat;
    """)
    m.shader("NORMAL", "Growth ridges and pores", ("SurfaceUV", "TissueUV"), """
        float2 uv = SurfaceUV.xy;
        float2 detail = 0.;
        #if defined(PIXELSHADER) && PIXELSHADER
            float2 stepSize = fwidth(uv);
            float resolve = 1.-smoothstep(.0025,.011,length(stepSize));
            float a = uv.x*6.2831853;
            float v = uv.y + .009*sin(5.*a + 13.*uv.y);
            // Tangent gradients of an irregular, warped height field. The
            // first and last meridians share samples around the forehead.
            float2 p = uv*float2(199.,95.) +
                       .78*sin(float2(9.*a+41.*uv.y, 13.*a-72.*uv.y)) +
                       .27*sin(float2(38.*a-153.*v, 25.*a+71.*v));
            float2 cell = floor(p);
            float4 ix = frac((cell.x + float4(0,1,0,1))/199.);
            float4 iy = cell.y + float4(0,0,1,1);
            float4 h = frac(ix*128.91 + iy*.13337);
            h = frac(h*(h+33.33)*(h*2.+.127));
            float2 uvCell = frac(p);
            float2 f = uvCell*uvCell*(3.-2.*uvCell);
            float2 slope = float2(lerp(h.y-h.x,h.w-h.z,f.y),lerp(h.z-h.x,h.w-h.y,f.x));
            slope *= 6.*uvCell*(1.-uvCell);
            float groove = sin(v*179. + sin(7.*a + 6.*v)) + .45*cos(421.*v);
            float plate = saturate(1. - abs(TissueUV.x-2.));
            detail = resolve * lerp(.048*slope, float2(.019*slope.x,.029*groove),plate);
        #endif
        return normalize(float3(detail,1.));
    """)
    m.value("SPECULAR", .46)
    m.shader("EMISSIVE_COLOR", "Light through the mantle", ("Dye", "Rim", "TissueUV"), """
        float mantle = saturate(1. - abs(TissueUV.x - 1.));
        float plate = saturate(1. - abs(TissueUV.x - 2.));
        float thin = mantle*(1. - saturate(TissueUV.y));
        float3 warm = float3(1.,.57,.32);
        float3 scatter = (.092 + .224*Rim)*Dye.rgb;
        float3 opal = .5+.5*cos(float3(.95,1.13,1.35)*(8.*Rim+2.5*TissueUV.y)+float3(3.,1.,2.));
        return scatter + (.09 + .21*thin)*Rim*warm
             + plate*(.05+.25*Rim)*(.37+opal)*float3(.65,.83,1.);
    """)


def eye(m):
    _normal(m)
    m.shader("BASE_COLOR", "Dark pupil and radial iris", ("Dye",), "return saturate(Dye.rgb);")
    m.value("ROUGHNESS", .116)
    m.value("SPECULAR", .59)
    m.shader("EMISSIVE_COLOR", "Sky reflected by the cornea", ("Rim", "Dye", "FilmNormal", "ViewRay"), """
        float3 reflected = reflect(-ViewRay.xyz, FilmNormal.xyz);
        float sky = smoothstep(.24,.65,reflected.z);
        float horizon = exp2(-43.*abs(reflected.z-.24));
        return .128*Dye.rgb + float3(.064,.14,.215) *
               (Rim*.65 + sky*(.29+.34*Rim) + .32*horizon);
    """)


def glass(m, mantle_finish=""):
    # UV1.x 1 marks fins. 2..3 transitions from the pelagic bell to the
    # adult envelope. A value of 4 marks a soft contact under each planted pad.
    _normal(m)
    m.shader("EMISSIVE_COLOR", "Veins and thin films",
             ("Dye", "SurfaceUV", "TissueUV", "Rim", "FilmNormal", "ViewRay", "Site", "SimSeconds"),
             caustics + """
        if(TissueUV.x > 3.5) return Dye.rgb;
        float2 st = SurfaceUV.xy;
        float angle = st.x*6.2831853;
        float thick = saturate(TissueUV.y);
        float3 reflected = reflect(-ViewRay.xyz,FilmNormal.xyz);
        float sky = smoothstep(.14,.93,reflected.z);
        float sheen = sky*(.17 + .32*Rim);
        float path = (5.4 + 1.51*thick + .49*cos(3.*angle+9.*st.y))*(1.41-.58*Rim);
        float3 spectral = .5+.5*cos(float3(1.51,1.88,2.21)*path+float3(.27,.43,.62));
        float3 veil = Dye.rgb*(.46 + .12*thick) + (.05+.24*Rim+sheen*.27)*spectral
                    + float3(.57,.78,.94)*(.44*Rim*Rim + .42*sheen);
        if (TissueUV.x > .5 && TissueUV.x < 1.5)
        {
            // Each vein sweeps out along a different bent line. A second
            // line branches from the first halfway to the edge.
            float crossPos = 2.*st.x-1.;
            float width = abs(crossPos);
            float bend = st.y*8.2 - width*(.42+.68*width)
                       + .16*sin(st.y*16.+crossPos*2.3) + .08*sin(st.y*31.+width*2.);
            float fork = bend - .84*max(0.,width-.36-.08*sin(22.*st.y));
            float2 edgeDist = abs(frac(float2(bend,fork)+.5)-.5);
            float2 aa = .045;
            #if defined(PIXELSHADER) && PIXELSHADER
                aa = max(.014,.65*fwidth(float2(bend,fork)));
            #endif
            float2 strands = (1.-smoothstep(0.,aa+.021*(1.-.61*width),edgeDist))
                           * min(1.,.043/aa);
            float network = max(strands.x,.79*strands.y*smoothstep(.31,.54,width));
            float border = smoothstep(.91,1.,width);
            float3 veinHue = lerp(Dye.rgb,float3(1.,.83,.64),.50);
            veil += veinHue*(network*(1.27-.54*width) + .58*border + .26*thick);
        }
        if (TissueUV.x > 1.5)
        {
            float adult = saturate(TissueUV.x-2.);
            float2 cell = st*float2(113.,57.) + .36*sin(float2(7.*angle+35.*st.y,4.*angle-27.*st.y));
            float2 id = floor(cell);
            id.x = fmod(id.x+113.,113.);
            float3 z = frac(id.xyx*float3(.1031,.11369,.13787));
            z += dot(z,z.yzx+19.19);
            float2 bead = frac((z.xx+z.yz)*z.zy);
            float2 delta = frac(cell)-.15-.70*bead;
            float pearl = saturate(1.-dot(delta,delta)*12.);
            float visible = 0.;
            #if defined(PIXELSHADER) && PIXELSHADER
                visible = 1.-smoothstep(.24,.9,length(fwidth(cell)));
            #endif
            float crease = .45*sin(3.*angle+st.y*14.) + .32*cos(7.*angle-21.*st.y);
            float arc = 7.*st.y + .18*sin(4.*angle+crease) + crease*.31;
            float fold = abs(frac(arc)-.5);
            float aa = .02;
            #if defined(PIXELSHADER) && PIXELSHADER
                aa = max(.014,.55*fwidth(arc));
            #endif
            float filament = (1.-smoothstep(0.,.015+aa,fold))*min(1.,.053/aa);
            float3 frost = lerp(float3(.64,.76,1.),Dye.rgb,.38);
            veil += (.53+.54*adult)*pearl*pearl*smoothstep(.72,.97,bead.y)*visible;
            veil += (1.-adult)*(sunlight*float3(.48,.96,1.)*(.33+.92*Rim) +
                    frost*(.23+.54*Rim+.49*filament*(.61+.58*crease)));
            veil += (.042+.19*Rim)*spectral + float3(.75,.82,1.)*sheen*sheen + .08*Dye.rgb*thick;
        """ + mantle_finish + """}
        return veil;
    """)
    m.shader("OPACITY", "Film density and soft shadow", ("Rim", "Coverage", "TissueUV", "SurfaceUV"), """
        float opacity = saturate(Coverage);
        if (TissueUV.x > 3.5)
        {
            float2 local = SurfaceUV.xy*2.-1.;
            float fade = saturate(1.-dot(local,local));
            return fade*fade*opacity;
        }
        float thickness = saturate(TissueUV.y);
        if (TissueUV.x < .5) return opacity*(.55+.36*Rim);
        if (TissueUV.x < 1.5) return opacity*(.43+.31*thickness+.22*Rim);
        return opacity*(.48+.145*thickness+.35*Rim);
    """)


def glow(m):
    m.shader("EMISSIVE_COLOR", "Bioluminescent pulse", ("Dye",), "return 3.05*Dye.rgb;")
    m.shader("OPACITY", "Signal strength", ("Coverage",), "return saturate(Coverage);")
