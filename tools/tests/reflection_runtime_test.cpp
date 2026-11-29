// Opt-in runtime regression using temporary client entities only.
#include "cbase.h"
#include "c_baseplayer.h"
#include "clientleafsystem.h"
#include "igamesystem.h"
#include "tier0/icommandline.h"

namespace
{
bool CheckReflection( C_BaseEntity *entity, bool expected, const char *phase )
{
    const bool valid = entity->GetRenderHandle() != INVALID_CLIENT_RENDER_HANDLE;
    const bool actual = entity->IsRenderingInFastReflections();
    const bool stored = ClientLeafSystem()->IsRenderingInFastReflections( entity->GetRenderHandle() );
    if ( !valid || actual != expected || stored != expected )
    {
        Warning( "[p2sdk-reflection-test] FAIL %s: valid=%d effective=%d stored=%d expected=%d\n",
                 phase, valid, actual, stored, expected );
        return false;
    }
    return true;
}

void RunReflectionRegression()
{
    C_BasePlayer *player = C_BasePlayer::GetLocalPlayer();
    if ( !player || !player->GetModel() )
    {
        Warning( "[p2sdk-reflection-test] FAIL: local player model unavailable\n" );
        return;
    }
    C_BaseEntity *entities[4] = {};
    bool ok = true;
    int checks = 0;
    for ( int i = 0; i < 4; ++i )
    {
        entities[i] = new C_BaseEntity;
        if ( !entities[i]->InitializeAsClientEntity( modelinfo->GetModelName( player->GetModel() ), false ) )
        {
            Warning( "[p2sdk-reflection-test] FAIL: test entity initialization\n" );
            ok = false;
            break;
        }
        entities[i]->AddToLeafSystem();
    }
    if ( ok )
    {
        // Root -> child -> grandchild; the fourth entity is an unmarked alternate parent.
        entities[1]->SetParent( entities[0] );
        entities[2]->SetParent( entities[1] );
        for ( int mask = 0; mask < 8; ++mask )
        {
            for ( int i = 0; i < 3; ++i )
                entities[i]->SetEffects( ( mask & ( 1 << i ) ) ? EF_MARKED_FOR_FAST_REFLECTION : 0 );
            for ( int i = 0; i < 3; ++i )
            {
                const bool expected = ( mask & ( ( 1 << ( i + 1 ) ) - 1 ) ) != 0;
                ok = CheckReflection( entities[i], expected, "ancestor combinations" ) && ok;
                ++checks;
            }
        }
        for ( int i = 0; i < 4; ++i ) entities[i]->ClearEffects();
        entities[0]->AddEffects( EF_MARKED_FOR_FAST_REFLECTION );
        ok = CheckReflection( entities[2], true, "add ancestor flag" ) && ok; ++checks;
        entities[1]->SetParent( entities[3] );
        ok = CheckReflection( entities[2], false, "reparent away" ) && ok; ++checks;
        entities[1]->SetParent( entities[0] );
        ok = CheckReflection( entities[2], true, "reparent back" ) && ok; ++checks;
        entities[0]->RemoveEffects( EF_MARKED_FOR_FAST_REFLECTION );
        ok = CheckReflection( entities[2], false, "remove ancestor flag" ) && ok; ++checks;
        entities[1]->AddEffects( EF_MARKED_FOR_FAST_REFLECTION );
        entities[0]->ClearEffects();
        ok = CheckReflection( entities[2], true, "child retains own flag" ) && ok; ++checks;
        entities[1]->ClearEffects();
        ok = CheckReflection( entities[2], false, "clear child flag" ) && ok; ++checks;
        ClientLeafSystem()->RenderInFastReflections( INVALID_CLIENT_RENDER_HANDLE, true );
        ok = !ClientLeafSystem()->IsRenderingInFastReflections( INVALID_CLIENT_RENDER_HANDLE ) && ok; ++checks;
    }
    for ( int i = 3; i >= 0; --i )
        if ( entities[i] ) entities[i]->GetClientNetworkable()->Release();
    Msg( "[p2sdk-reflection-test] %s: %d hierarchy/flag checks; temporary entities released\n", ok ? "PASS" : "FAIL", checks );
}

class ReflectionRegressionSystem : public CAutoGameSystemPerFrame
{
    bool ran;
public:
    ReflectionRegressionSystem() : CAutoGameSystemPerFrame( "SDK reflection regression" ), ran(false) {}
    void LevelInitPreEntity() override { ran = false; }
    void Update( float ) override
    {
        if ( ran || !CommandLine()->FindParm( "-p2sdk-test-reflections" ) ||
             !engine->IsInGame() || !C_BasePlayer::GetLocalPlayer() || gpGlobals->curtime < 2.0f ) return;
        ran = true;
        RunReflectionRegression();
    }
} s_reflectionRegressionSystem;
}
