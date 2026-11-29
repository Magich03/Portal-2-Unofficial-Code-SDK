// Portal 2 credits: authored text/timing over the looping Bink background.
// Reference: CHudPortalCredits::PreparePortalOutroCredits and Paint (2014 PDB).
void CHudPortalCredits::PrepareNativeCredits()
{
    PrepareCredits( "OutroCreditsNames" );
    int width, height;
    GetHudSize( width, height );
    SetBounds( 0, 0, width, height );
    SetPaintBackgroundEnabled( false );
    m_flLyricsStartTime = gpGlobals->curtime;
    m_iCurrentLowY = 0;
    m_iYOffsetNames = -1;
    m_bLastOneInPlace = false;
    int chars = 0;
    FOR_EACH_VEC( m_CreditsList, i ) chars += Q_strlen( m_CreditsList[i].szCreditName );
    float start = m_flScrollCreditsStart;
    FOR_EACH_VEC( m_CreditsList, i )
    {
        portalcreditname_t &credit = m_CreditsList[i];
        credit.flTimeInit = m_flScrollTime * Q_strlen( credit.szCreditName ) / MAX( chars, 1 );
        credit.flTimeStart = start;
        start += credit.flTimeInit;
        credit.flTimeEnd = start;
    }
    m_pNativeVideo = new HUDVideoPanel( GetClientMode()->GetViewport(), "PortalCreditsBackground" );
    m_pNativeVideo->SetBounds( 0, 0, width, height );
    m_pNativeVideo->SetLoopVideo( "sp_credits_bg" );
    m_pNativeVideo->SetVisible( true );
    m_pNativeVideo->SetZPos( -1 );
    SetActive( true );
    SetVisible( true );
    MoveToFront();
    engine->ClientCmd( "hud_subtitles resource/cheaptitles/credits_song_captions.txt" );
    Msg( "[native-credits] names=%d lyrics=%d background=sp_credits_bg\n", m_CreditsList.Count(), m_LyricsList.Count() );
}

void CHudPortalCredits::DrawNativeCredits()
{
    if ( m_bLastOneInPlace ) return;
    const float elapsed = gpGlobals->curtime - m_flLyricsStartTime;
    int width, height;
    GetHudSize( width, height );
    // Retail places the text inside a 16:9 image with a 7.5% margin.
    const float imageHeight = MIN( (float)height, width * 9.0f / 16.0f );
    const float imageWidth = imageHeight * 16.0f / 9.0f;
    const int marginX = (width - imageWidth) * 0.5f + width * 0.075f;
    const int marginY = (height - imageHeight) * 0.5f + height * 0.075f;
    vgui::IScheme *scheme = vgui::scheme()->GetIScheme( vgui::scheme()->GetScheme( "ClientScheme" ) );
    const bool cursor = ((int)(elapsed / MAX( m_flCursorBlinkTime, 0.05f )) & 1) != 0;
    int currentLyric = -1;
    FOR_EACH_VEC( m_LyricsList, i )
    {
        if ( elapsed < m_LyricsList[i].flTimeStart ) break;
        currentLyric = i;
        if ( m_LyricsList[i].bReset ) m_iCurrentLowY = i;
    }
    for ( int i = m_iCurrentLowY; i <= currentLyric; ++i )
    {
        portalcreditname_t &line = m_LyricsList[i];
        wchar_t text[256];
        Q_wcsncpy( text, line.szLyricLine, sizeof(text) );
        int length = Q_wcslen( text );
        if ( i == currentLyric && elapsed < line.flTimeEnd && line.flTimeInit > 0 )
        {
            int typed = clamp( (int)((elapsed-line.flTimeStart) / line.flTimeInit * length) + 1, 0, length );
            text[typed] = 0;
            if ( cursor && typed < 254 ) { text[typed] = L'_'; text[typed+1] = 0; }
        }
        vgui::HFont font = scheme->GetFont( line.szFontName, true );
        vgui::surface()->DrawSetTextFont( font );
        vgui::surface()->DrawSetTextColor( m_nativeLyricsColor );
        vgui::surface()->DrawSetTextPos( marginX + line.iXOffset, marginY + line.flYPos );
        vgui::surface()->DrawUnicodeString( text );
    }
    int currentName = -1;
    FOR_EACH_VEC( m_CreditsList, i )
    {
        if ( elapsed < m_CreditsList[i].flTimeStart ) break;
        currentName = i;
    }
    int y = height - marginY;
    for ( int i = currentName; i >= 0; --i )
    {
        portalcreditname_t &credit = m_CreditsList[i];
        vgui::HFont font = scheme->GetFont( credit.szFontName, true );
        y -= vgui::surface()->GetFontTall( font ) + m_flSeparation;
        if ( y < (height-imageHeight)*0.5f + imageHeight*0.2f ) break;
        wchar_t text[256];
        if ( credit.szCreditName[0] == '#' && g_pVGuiLocalize->Find( credit.szCreditName ) )
            Q_wcsncpy( text, g_pVGuiLocalize->Find( credit.szCreditName ), sizeof(text) );
        else
            g_pVGuiLocalize->ConvertANSIToUnicode( credit.szCreditName, text, sizeof(text) );
        int length = Q_wcslen( text );
        if ( i == currentName && elapsed < credit.flTimeEnd && credit.flTimeInit > 0 )
        {
            int typed = clamp( (int)((elapsed-credit.flTimeStart) / credit.flTimeInit * length)+1, 0, length );
            text[typed] = 0;
            if ( !cursor && typed < 254 ) { text[typed] = L'_'; text[typed+1] = 0; }
        }
        int textWidth, textHeight;
        vgui::surface()->GetTextSize( font, text, textWidth, textHeight );
        vgui::surface()->DrawSetTextFont( font );
        vgui::surface()->DrawSetTextColor( m_nativeNamesColor );
        vgui::surface()->DrawSetTextPos( width-marginX-textWidth, y );
        vgui::surface()->DrawUnicodeString( text );
    }
    if ( m_CreditsList.Count() && elapsed > m_CreditsList.Tail().flTimeEnd + 4.0f )
    {
        m_bLastOneInPlace = true;
        if ( m_pNativeVideo.Get() ) { delete m_pNativeVideo.Get(); m_pNativeVideo = NULL; }
        SetActive( false );
        SetVisible( false );
        engine->ClientCmd( "playvideo_exitcommand_nointerrupt sp_ending_callback disconnect" );
        Msg( "[native-credits] playing ending callback\n" );
    }
}
