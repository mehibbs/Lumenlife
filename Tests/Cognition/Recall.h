// Re-evaluate one readout with the same senses and post-update weights.
// No new inference in the world. Hold compensation, exploration and the
// hand out of the comparison. A sign change here is in preference only.
static float turn_without(const Mote *a,const SocialBody *social,int mode){
    float input[F],f[F];
    memcpy(input,a->input[0],sizeof input);
    if(mode==1)memset(input+IN,0,HID*sizeof(float));
    if(mode==2)input[F-1]=0;
    memcpy(f,input,sizeof f);
    for(int j=0;j<HID;j++){
        float h=input[IN+j],z=dot(a->hidden[j],input),inv=1/root(1+z*z);
        f[IN+j]=h+leak(j)*(z*inv-h);
    }
    float mu=dot(a->brain[0],f);
    if(social)mu+=social->drive[0];
    if(!mode)assert(sat(mu)==a->probs[0]);
    return sat(mu);
}
static int opposite(float x,float y){return (x>0&&y<0)||(x<0&&y>0);}
