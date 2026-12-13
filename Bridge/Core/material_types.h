#pragma once
// Pointer-free POD, usable from C and from the native renderer. All lengths
// are in simulation units. Zero means no link, grip, actor or recorded tick.
enum { MAT_MAX=192, MAT_LINKS=3, MAT_VISITORS=256 };
enum { MAT_NO_GRIP=1, MAT_NO_COVER=2, MAT_WILD_COVER=4 };
typedef struct {
    float x,y,half,width,angle,wet,wear,grabOffset;
    int owner,maker,gen,links[3],born,placed,moveTick,toolTick;
    int builder,user,userGen,useTick,uses,shared,returns;
    float saved,jointSaved;
    float settledX,settledY,settledAngle;
    // Position before the current pull and that before the last placement.
    float liftX,liftY,liftAngle,priorX,priorY,priorAngle,originX,originY,originAngle;
    float torque,slipX,slipY;
    int moving,grabTick,joined,broken,fixed,revision,paid,previousWorker;
    int lastPartner,foreignTick,foreignUser,foreignGen;
} LLFrond;

typedef struct {
    int actor,piece,revision,tick,paid;
    float energy;
    int visited,visitRevision,visitBorn,visitTick,away;
} LLExposure;

typedef struct {
    int count,grips,moves,placements,useful,uses,shared,joins,breaks,links,returns,repairs;
    int firstMove,firstTool,firstBuild,firstShared,firstRepair,firstSite;
    int lastPiece,lastActor,lastUser;
    float saved;
    int sitePiece,siteMaker,siteUser,siteCount,siteMakers,siteUsers,siteAge;
    int controls;
    int movePiece,toolPiece,buildPiece,sharedPiece,repairPiece;
    float siteX,siteY,siteSaved;
    int siteGen,siteOldest,siteFirst,siteLast,firstCarry,firstUse;
    LLFrond pieces[MAT_MAX];
    LLExposure visits[MAT_VISITORS];
} LLMaterials;
