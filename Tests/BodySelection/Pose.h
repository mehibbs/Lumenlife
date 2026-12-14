static int pose_valid(const LLShoreBody *b){
    const LLShoreGrip *g=&b->grip;
    if(g->pairs<2||g->pairs>LL_SHORE_PAIRS||g->boundPair<0||g->boundPair>g->pairs)return 0;
    if(g->activePair<0||g->activePair>g->pairs||!!g->activePair!=!!g->reed.slot)return 0;
    if(g->activePair&&g->boundPair!=g->activePair)return 0;
    // Neither an older rule nor an inert record provides mechanics.
    if(!b->poseValid)return 1;
    if(b->appliedBias!=(b->scope.rules==LL_RULE_WORKING_SHORE_V2?b->birth.bias:0))return 0;
    int supportPairs=0;
    for(int i=0;i<g->pairs;i++){
        const LLShorePair *p=b->pair+i;
        int supporting=0;
        for(int k=0;k<2;k++){
            float foot=p->support[k],stroke=p->stroke[k];
            int label=p->contact[k];
            if(!(foot>=0&&stroke>=0))return 0;
            if(g->activePair==i+1){
                if(label!=LL_SHORE_GRASP||foot||stroke)return 0;
                continue;
            }
            if(foot>0)supporting=1;
            if(foot>stroke&&label!=LL_SHORE_FOOT)return 0;
            if(stroke>foot&&label!=LL_SHORE_PADDLE)return 0;
            if(foot==stroke&&foot>0&&label!=LL_SHORE_FOOT)return 0;
            if(!foot&&!stroke&&label!=LL_SHORE_NO_CONTACT)return 0;
        }
        supportPairs+=supporting;
    }
    return b->supportCount==supportPairs;
}
