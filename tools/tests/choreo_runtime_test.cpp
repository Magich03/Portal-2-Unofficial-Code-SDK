// Runs against the game's allocator and engine imports; touches no map entities.
#include "cbase.h"
#include "igamesystem.h"
#include "tier0/icommandline.h"
#include "choreoscene.h"
#include "choreoactor.h"
#include "choreochannel.h"
#include "tier1/utlbuffer.h"
#include "tier1/utlstring.h"

namespace
{
class TestSceneStrings : public IChoreoStringPool
{
public:
    short FindOrAddString( const char *text ) override
    {
        for ( int i = 0; i < strings.Count(); ++i )
            if ( !Q_strcmp( strings[i].String(), text ) ) return static_cast<short>( i );
        return static_cast<short>( strings.AddToTail( CUtlString( text ) ) );
    }
    bool GetString( short id, char *output, int size ) override
    {
        if ( id < 0 || id >= strings.Count() || size <= 0 ) return false;
        Q_strncpy( output, strings[id].String(), size );
        return true;
    }
    CUtlVector<CUtlString> strings;
};
}
CON_COMMAND_F( p2sdk_test_choreo, "Test choreography binary serialization and ownership without changing the map.", FCVAR_CHEAT )
{
    TestSceneStrings strings;
    CChoreoScene source( nullptr );
    CChoreoActor *actor = source.AllocActor();
    actor->SetName( "sdk_actor" );
    CChoreoChannel *channel = source.AllocChannel();
    channel->SetName( "sdk_channel" );
    channel->SetActor( actor );
    actor->AddChannel( channel );
    CChoreoEvent *event = source.AllocEvent();
    event->SetType( CChoreoEvent::GENERIC );
    event->SetName( "sdk_event" );
    event->SetParameters( "sdk_parameter" );
    event->SetStartTime( 0.5f );
    event->SetEndTime( 2.5f );
    event->SetActor( actor );
    event->SetChannel( channel );
    channel->AddEvent( event );
    CUtlBuffer data;
    source.SaveToBinaryBuffer( data, 0x12345678, &strings );
    unsigned int crc = 0;
    bool ok = data.IsValid() && CChoreoScene::GetCRCFromBinaryBuffer( data, crc ) && crc == 0x12345678;
    CChoreoScene restored( nullptr );
    ok = ok && restored.RestoreFromBinaryBuffer( data, "sdk_roundtrip.vcd", &strings ) && data.IsValid();
    ok = ok && restored.GetNumEvents() == 1 && restored.GetNumActors() == 1;
    if ( ok )
    {
        CChoreoEvent *result = restored.GetEvent( 0 );
        CChoreoActor *owner = restored.GetActor( 0 );
        ok = !Q_strcmp( result->GetName(), "sdk_event" ) && !Q_strcmp( result->GetParameters(), "sdk_parameter" )
            && result->GetType() == CChoreoEvent::GENERIC && result->GetStartTime() == 0.5f && result->GetEndTime() == 2.5f
            && result->GetActor() == owner && owner->GetNumChannels() == 1
            && result->GetChannel() == owner->GetChannel( 0 ) && owner->GetChannel( 0 )->GetEvent( 0 ) == result;
        CChoreoScene copy( nullptr );
        copy = restored;
        ok = ok && copy.GetNumEvents() == 1 && copy.GetEvent( 0 ) != result
            && copy.GetEvent( 0 )->GetActor() == copy.GetActor( 0 );
    }
    Msg( "[p2sdk-choreo-test] %s: binary CRC, event fields, actor/channel ownership, deep copy\n", ok ? "PASS" : "FAIL" );
}

namespace
{
class ChoreoRegressionSystem : public CAutoGameSystem
{
public:
    ChoreoRegressionSystem() : CAutoGameSystem( "SDK choreography regression" ) {}
    void LevelInitPostEntity() override
    {
        if ( CommandLine()->FindParm( "-p2sdk-test-choreo" ) )
        {
            CCommand args;
            p2sdk_test_choreo( args );
        }
    }
} s_choreoRegressionSystem;
}
