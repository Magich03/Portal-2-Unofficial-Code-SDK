# Foundation libraries built from source. They replace the legacy Alien Swarm
# archives in the game DLLs and are compiled against this SDK's public headers,
# so every class shared with game code (ConVar, KeyValues, CUtlBuffer...) has
# the layout the game code is compiled with.
function(p2_source_library name)
    add_library(${name} STATIC ${ARGN})
    target_include_directories(${name} PRIVATE src/public src/public/tier0 src/public/tier1 src/public/tier2
        src/public/tier3 src/common)
    target_compile_definitions(${name} PRIVATE WIN32 _WIN32 _LIB COMPILER_MSVC COMPILER_MSVC32
        PORTAL2_NATIVE RAD_TELEMETRY_DISABLED _CRT_SECURE_NO_WARNINGS _CRT_NONSTDC_NO_DEPRECATE
        "$<$<CONFIG:Debug>:_DEBUG;DEBUG>")
    target_compile_options(${name} PRIVATE /W3 /MP2 /fp:fast /GR /Zc:forScope /arch:SSE /Gw /wd4316)
endfunction()

p2_source_library(tier1
    src/tier1/bitbuf.cpp
    src/tier1/byteswap.cpp
    src/tier1/characterset.cpp
    src/tier1/checksum_crc.cpp
    src/tier1/checksum_md5.cpp
    src/tier1/convar.cpp
    src/tier1/datamanager.cpp
    src/tier1/exprevaluator.cpp
    src/tier1/generichash.cpp
    src/tier1/interface.cpp
    src/tier1/keyvalues.cpp
    src/tier1/lzmaDecoder.cpp
    src/tier1/mempool.cpp
    src/tier1/memstack.cpp
    src/tier1/newbitbuf.cpp
    src/tier1/rangecheckedvar.cpp
    src/tier1/splitstring.cpp
    src/tier1/string_compare.cpp
    src/tier1/stringpool.cpp
    src/tier1/strtools.cpp
    src/tier1/tier1.cpp
    src/tier1/timeutils.cpp
    src/tier1/uniqueid.cpp
    src/tier1/utlbuffer.cpp
    src/tier1/utlbufferutil.cpp
    src/tier1/utlsoacontainer.cpp
    src/tier1/utlstring.cpp
    src/tier1/utlsymbol.cpp)
target_compile_definitions(tier1 PRIVATE TIER1_STATIC_LIB)
target_link_libraries(tier1 PRIVATE Rpcrt4)

p2_source_library(tier2
    src/public/materialsystem/MaterialSystemUtil.cpp
    src/tier2/beamsegdraw.cpp
    src/tier2/fileutils.cpp
    src/tier2/interval.cpp
    src/tier2/meshutils.cpp
    src/tier2/renderutils.cpp
    src/tier2/resourceprecacher.cpp
    src/tier2/schemaclassbinding.cpp
    src/tier2/tier2.cpp
    src/tier2/utlstreambuffer.cpp)

p2_source_library(tier3
    src/tier3/mdlutils.cpp
    src/tier3/tier3.cpp)

p2_source_library(vgui_controls
    src/vgui2/vgui_controls/AnimatingImagePanel.cpp
    src/vgui2/vgui_controls/AnimationController.cpp
    src/vgui2/vgui_controls/BitmapImagePanel.cpp
    src/vgui2/vgui_controls/BuildFactoryHelper.cpp
    src/vgui2/vgui_controls/BuildGroup.cpp
    src/vgui2/vgui_controls/BuildModeDialog.cpp
    src/vgui2/vgui_controls/Button.cpp
    src/vgui2/vgui_controls/CheckButton.cpp
    src/vgui2/vgui_controls/CircularProgressBar.cpp
    src/vgui2/vgui_controls/ComboBox.cpp
    src/vgui2/vgui_controls/CvarToggleCheckButton.cpp
    src/vgui2/vgui_controls/Divider.cpp
    src/vgui2/vgui_controls/EditablePanel.cpp
    src/vgui2/vgui_controls/ExpandButton.cpp
    src/vgui2/vgui_controls/FileOpenDialog.cpp
    src/vgui2/vgui_controls/FocusNavGroup.cpp
    src/vgui2/vgui_controls/Frame.cpp
    src/vgui2/vgui_controls/GraphPanel.cpp
    src/vgui2/vgui_controls/Image.cpp
    src/vgui2/vgui_controls/ImageList.cpp
    src/vgui2/vgui_controls/ImagePanel.cpp
    src/vgui2/vgui_controls/InputDialog.cpp
    src/vgui2/vgui_controls/Label.cpp
    src/vgui2/vgui_controls/ListPanel.cpp
    src/vgui2/vgui_controls/ListViewPanel.cpp
    src/vgui2/vgui_controls/Menu.cpp
    src/vgui2/vgui_controls/MenuBar.cpp
    src/vgui2/vgui_controls/MenuButton.cpp
    src/vgui2/vgui_controls/MenuItem.cpp
    src/vgui2/vgui_controls/MessageBox.cpp
    src/vgui2/vgui_controls/Panel.cpp
    src/vgui2/vgui_controls/PanelListPanel.cpp
    src/vgui2/vgui_controls/ProgressBar.cpp
    src/vgui2/vgui_controls/PropertyDialog.cpp
    src/vgui2/vgui_controls/PropertyPage.cpp
    src/vgui2/vgui_controls/PropertySheet.cpp
    src/vgui2/vgui_controls/QueryBox.cpp
    src/vgui2/vgui_controls/RadioButton.cpp
    src/vgui2/vgui_controls/RichText.cpp
    src/vgui2/vgui_controls/ScalableImagePanel.cpp
    src/vgui2/vgui_controls/ScrollBar.cpp
    src/vgui2/vgui_controls/ScrollBarSlider.cpp
    src/vgui2/vgui_controls/SectionedListPanel.cpp
    src/vgui2/vgui_controls/Slider.cpp
    src/vgui2/vgui_controls/TextEntry.cpp
    src/vgui2/vgui_controls/TextImage.cpp
    src/vgui2/vgui_controls/ToggleButton.cpp
    src/vgui2/vgui_controls/ToolWindow.cpp
    src/vgui2/vgui_controls/Tooltip.cpp
    src/vgui2/vgui_controls/TreeView.cpp
    src/vgui2/vgui_controls/TreeViewListControl.cpp
    src/vgui2/vgui_controls/URLLabel.cpp
    src/vgui2/vgui_controls/consoledialog.cpp
    src/vgui2/vgui_controls/controls.cpp
    src/vgui2/vgui_controls/tgaimagepanel.cpp)

p2_source_library(matsys_controls
    src/vgui2/matsys_controls/manipulator.cpp
    src/vgui2/matsys_controls/matsyscontrols.cpp
    src/vgui2/matsys_controls/mdlpanel.cpp
    src/vgui2/matsys_controls/potterywheelpanel.cpp)

p2_source_library(videocfg
    src/videocfg/videocfg.cpp)
target_include_directories(videocfg PRIVATE src/public/videocfg)
