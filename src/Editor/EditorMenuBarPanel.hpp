#pragma once
#include <functional>
#include <string>
namespace ember
{
struct EditorMenuBarContext
{
 bool isPlaying=false, sceneDirty=false, scriptSourceDirty=false, canExport=false, canUndo=false, canRedo=false, sceneEmpty=true, selectionEmpty=true, hasCustomTheme=false, isDarkTheme=false, isLightTheme=false;
 bool& consoleOpen; bool& showDocumentationCenter; bool& showCodeRelationshipGraph; bool& showScriptSourceEditor; bool& resetDockLayoutRequested;
 const std::string& studioBrandName;
 std::function<void()> openProject, prepareNewProject, saveScene, loadScene, prepareExport, requestExit, undoScene, redoScene, createEntity, selectAllEntities, duplicateSelectedEntity, deleteSelectedEntity, startPlayMode, stopPlayMode, studioBranding, importTheme, exportTheme, setDarkTheme, setLightTheme, closeScriptEditorWarning, openWorkspaceHelp, openComponentHelp, refreshAssets;
};
class EditorMenuBarPanel { public: static void Draw(EditorMenuBarContext& context); };
} // namespace ember
