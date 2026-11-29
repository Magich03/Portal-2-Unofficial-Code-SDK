#pragma once
#include <string>
#include "particle_world_collision.h"
class WorldCollisionQuery final : public CBaseAppSystem<IParticleSystemQuery>
{
public:
    std::vector<Vector> lightingOrigins;
    void SetUpLightingEnvironment(const Vector &origin) override { lightingOrigins.push_back(origin); }
    bool editor=false;
    bool IsEditor() override { return editor; }
    std::vector<Vector> lightingQueries;
    Color lightingColor=Color(255,255,255,255);
    void GetLightingAtPoint(const Vector &origin, Color &tint) override
    { lightingQueries.push_back(origin);tint=lightingColor; }
    struct Call { Vector start, end; unsigned int mask; const IHandleEntity *ignore; int group; };
    std::vector<Call> calls;
    float fraction = .25f;
    bool startSolid = false;
    bool pointSolid = false;
    int solidQueries = 0;
    struct HitboxCall { CParticleCollection *particles; int controlPoint, capacity; ModelHitBoxInfo_t *buffer; std::string set; };
    std::vector<HitboxCall> hitboxCalls;
    int hitboxCount = 0;
    struct PointCall { CParticleCollection *particles; int cp; Vector position; bool bounds; };
    std::vector<PointCall> pointCalls;
    bool IsPointInControllingObjectHitBox(CParticleCollection *particles, int cp, Vector pos, bool bounds) override
    {
        pointCalls.push_back({particles,cp,pos,bounds});
        return pos.x>=0;
    }
    int GetControllingObjectHitBoxInfo(CParticleCollection *particles, int cp, int capacity,
        ModelHitBoxInfo_t *buffer, const char *set) override
    {
        hitboxCalls.push_back({particles,cp,capacity,buffer,set});
        for (int i=0;i<hitboxCount;++i)
            buffer[i].m_vecBoxMins.Init(float(hitboxCalls.size()),float(i),-1);
        return hitboxCount;
    }
    std::vector<std::string> collisionGroupNames;
    int collisionGroupResult=17;
    int GetCollisionGroupFromName(const char *name) override { collisionGroupNames.push_back(name);return collisionGroupResult; }
    void TraceLine(const Vector &start, const Vector &end, unsigned int mask, const IHandleEntity *ignore, int group, CBaseTrace *trace) override
    {
        calls.push_back({start,end,mask,ignore,group});
        trace->fraction = fraction;
        trace->startsolid = startSolid;
        trace->plane.normal.Init(0,0,1);
        trace->endpos.Init(99999,99999,99999);
    }
    bool IsPointInSolid(const Vector &, int) override { ++solidQueries; return pointSolid; }
    void GetRandomPointsOnControllingObjectHitBox(CParticleCollection *, int, int count, float, int,
        Vector *points, Vector, Vector *, int *, int, const char *) override
    {
        for (int i=0; i<count; ++i) points[i].Init();
    }
    void GetClosestControllingObjectHitBox(CParticleCollection *, int, int count, float,
        Vector *, Vector *relative, int *indices, int, const char *) override
    {
        for (int i=0; i<count; ++i)
        {
            if (indices) indices[i]=0;
            if (relative) relative[i].Init();
        }
    }
    void TraceAgainstRayTraceEnv(int, const FourRays &, fltx4, fltx4,
        RayTracingResult *result, int32) const override
    {
        result->HitDistance=ReplicateX4(1.0f);
        result->surface_normal.DuplicateVector(vec3_origin);
    }
    Vector playerPosition=vec3_origin,playerForward=Vector(1,0,0),playerRight=Vector(0,-1,0),playerUp=Vector(0,0,1);
    int playerPositionCalls=0,playerEyeCalls=0;
    Vector GetLocalPlayerPos() override {++playerPositionCalls;return playerPosition;}
    void GetLocalPlayerEyeVectors(Vector *forward,Vector *right,Vector *up) override {++playerEyeCalls;*forward=playerForward;if(right)*right=playerRight;if(up)*up=playerUp;}
    Vector viewOrigin=vec3_origin; int viewOriginCalls=0;
    Vector GetCurrentViewOrigin() override { ++viewOriginCalls;return viewOrigin; }
    int GetActivityCount() override { return 0; }
    float pixelVisibility=0.0f;int pixelCalls=0;Vector pixelOrigin;float pixelScale=0;
    float GetPixelVisibility(int *handle,const Vector &origin,float scale) override
    { ++pixelCalls;pixelOrigin=origin;pixelScale=scale;if(handle)*handle=73;return pixelVisibility; }
    void PreSimulate() override {}
    void PostSimulate() override {}
    void DebugDrawLine(const Vector &, const Vector &, int, int, int, bool, float) override {}
    struct ModelDraw { void *model;matrix3x4_t transform;CParticleCollection *particles;int index,body,submodel,skin,activity;float rate,r,g,b,a; };
    std::vector<ModelDraw> modelDraws;std::vector<std::string> modelNames,activityNames;
    int beginModels=0,finishModels=0,modelCount=-1;Vector modelCenter;
    void *GetModel(const char *name) override { modelNames.push_back(name);return this; }
    int GetActivityNumber(void *model,const char *name) override
    { if(model!=this)std::abort();activityNames.push_back(name);return 42; }
    void BeginDrawModels(int count,const Vector &center,CParticleCollection *) override
    { ++beginModels;modelCount=count;modelCenter=center; }
    void FinishDrawModels(CParticleCollection *) override { ++finishModels; }
    void DrawModel(void *model,const matrix3x4_t &transform,CParticleCollection *particles,int index,int body,int submodel,
        int skin,int activity,float rate,float r,float g,float b,float a) override
    {
        ModelDraw draw;draw.model=model;memcpy(&draw.transform,&transform,sizeof(transform));draw.particles=particles;
        draw.index=index;draw.body=body;draw.submodel=submodel;draw.skin=skin;draw.activity=activity;
        draw.rate=rate;draw.r=r;draw.g=g;draw.b=b;draw.a=a;modelDraws.push_back(draw);
    }
    struct ProjectionCall { int id; IMaterial *material; Vector position; float radius,rotation,r,g,b,alpha; void *prior; };
    std::vector<ProjectionCall> projections;
    void UpdateProjectedTexture(int id, IMaterial *material, Vector &position, float radius, float rotation,
        float r, float g, float b, float alpha, void *&handle) override
    {
        projections.push_back({id,material,position,radius,rotation,r,g,b,alpha,handle});
        handle=this;
    }
};
