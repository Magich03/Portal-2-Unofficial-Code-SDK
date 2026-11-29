// Interface factory lifetime and alias regression tests; no engine DLL required.
#include "interfaces/interfaces.h"
#include <cstdio>
#include <cstring>

namespace
{
int firstService, secondService, fileService, externalService;
int failures = 0;
void Check( bool condition, const char *message )
{
    if ( !condition ) { std::fprintf( stderr, "%s\n", message ); ++failures; }
}
void *FirstFactory( const char *name, int * )
{
    return std::strcmp( name, CVAR_INTERFACE_VERSION ) == 0 ? &firstService : nullptr;
}
void *SecondFactory( const char *name, int * )
{
    if ( std::strcmp( name, CVAR_INTERFACE_VERSION ) == 0 ) return &secondService;
    if ( std::strcmp( name, FILESYSTEM_INTERFACE_VERSION ) == 0 ) return &fileService;
    return nullptr;
}
void *MissingFactory( const char *, int * ) { return nullptr; }
}
int main()
{
    // Initial resolution uses the first provider and keeps manually assigned globals.
    g_pInputSystem = reinterpret_cast<IInputSystem *>( &externalService );
    CreateInterfaceFn factories[] = { FirstFactory, SecondFactory };
    ConnectInterfaces( factories, 2 );
    Check( cvar == reinterpret_cast<ICvar *>( &firstService ), "first provider must win" );
    Check( cvar == g_pCVar, "cvar aliases must match" );
    Check( g_pFullFileSystem == reinterpret_cast<IFileSystem *>( &fileService ), "fallback provider must be tried" );
    Check( g_pInputSystem == reinterpret_cast<IInputSystem *>( &externalService ), "preassigned service must survive initial connect" );

    // Explicit replacement updates every alias, including a missing provider.
    ReconnectInterface( SecondFactory, CVAR_INTERFACE_VERSION );
    Check( cvar == reinterpret_cast<ICvar *>( &secondService ) && cvar == g_pCVar, "reconnect must update aliases" );
    ReconnectInterface( MissingFactory, CVAR_INTERFACE_VERSION );
    Check( !cvar && !g_pCVar, "missing replacement must clear aliases" );
    ReconnectInterface( FirstFactory, CVAR_INTERFACE_VERSION );

    // Nested disconnect must not release services owned by the first connection.
    CreateInterfaceFn nested[] = { SecondFactory };
    ConnectInterfaces( nested, 1 );
    DisconnectInterfaces();
    Check( cvar == reinterpret_cast<ICvar *>( &secondService ), "nested disconnect released outer service" );
    DisconnectInterfaces();
    Check( !cvar && !g_pCVar && !g_pFullFileSystem, "outer disconnect must clear acquired services" );
    DisconnectInterfaces(); // harmless unmatched disconnect, no negative depth

    // Repeat initialization after shutdown, including an empty connection.
    ConnectInterfaces( nullptr, 0 );
    DisconnectInterfaces();
    ConnectInterfaces( nested, 1 );
    Check( cvar == reinterpret_cast<ICvar *>( &secondService ), "reinitialization failed" );
    DisconnectInterfaces();
    Check( !cvar && !g_pFullFileSystem, "reinitialization leaked a service" );
    ReconnectInterface( nullptr, CVAR_INTERFACE_VERSION );
    ReconnectInterface( FirstFactory, nullptr );
    return failures ? 1 : 0;
}
