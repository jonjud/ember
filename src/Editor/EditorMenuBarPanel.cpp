#include "Editor/EditorMenuBarPanel.hpp"
#include <imgui.h>
namespace ember
{
void EditorMenuBarPanel::Draw(EditorMenuBarContext& context)
{
 bool openNewProjectPopup=false, openExportPopup=false;
 if(!ImGui::BeginMainMenuBar()) return;
 if(ImGui::BeginMenu("File")) {
  const bool canOpenProject=!context.isPlaying&&!context.sceneDirty&&!context.scriptSourceDirty;
  if(ImGui::MenuItem("Open Project...",nullptr,false,canOpenProject)) context.openProject();
  ImGui::Separator();
  if(ImGui::MenuItem("New Project...",nullptr,false,canOpenProject)){context.prepareNewProject();openNewProjectPopup=true;}
  ImGui::Separator(); ImGui::BeginDisabled(context.isPlaying);
  if(ImGui::MenuItem("Save Scene","Ctrl+S")) context.saveScene();
  if(ImGui::MenuItem("Load Scene")) context.loadScene();
  ImGui::EndDisabled(); ImGui::Separator();
  if(ImGui::MenuItem("Export Windows Game...",nullptr,false,context.canExport)){context.prepareExport();openExportPopup=true;}
  ImGui::Separator(); if(ImGui::MenuItem("Exit")) context.requestExit(); ImGui::EndMenu();
 }
 if(ImGui::BeginMenu("Edit")) {
  ImGui::BeginDisabled(context.isPlaying||!context.canUndo); if(ImGui::MenuItem("Undo","Ctrl+Z"))context.undoScene(); ImGui::EndDisabled();
  ImGui::BeginDisabled(context.isPlaying||!context.canRedo); if(ImGui::MenuItem("Redo","Ctrl+Y"))context.redoScene(); ImGui::EndDisabled(); ImGui::EndMenu();
 }
 if(ImGui::BeginMenu("Entity")) {
  if(ImGui::MenuItem("Create Empty Entity"))context.createEntity(); ImGui::Separator();
  ImGui::BeginDisabled(context.isPlaying||context.sceneEmpty); if(ImGui::MenuItem("Select All","Ctrl+A"))context.selectAllEntities(); ImGui::EndDisabled();
  ImGui::BeginDisabled(context.isPlaying||context.selectionEmpty); if(ImGui::MenuItem("Duplicate Selected","Ctrl+D"))context.duplicateSelectedEntity(); if(ImGui::MenuItem("Delete Selected","Delete"))context.deleteSelectedEntity(); ImGui::EndDisabled(); ImGui::EndMenu();
 }
 if(ImGui::BeginMenu("Scene")) { if(!context.isPlaying&&ImGui::MenuItem("Play","F5"))context.startPlayMode(); if(context.isPlaying&&ImGui::MenuItem("Stop","Shift+F5"))context.stopPlayMode(); ImGui::EndMenu(); }
 if(ImGui::BeginMenu("Appearance")) {
  if(!context.studioBrandName.empty())ImGui::TextDisabled("Studio: %s",context.studioBrandName.c_str());
  if(ImGui::MenuItem("Studio Branding..."))context.studioBranding(); if(ImGui::MenuItem("Import Theme..."))context.importTheme(); if(ImGui::MenuItem("Export Theme..."))context.exportTheme(); ImGui::Separator();
  if(context.hasCustomTheme)ImGui::MenuItem("Custom",nullptr,true,false);
  if(ImGui::MenuItem("Dark",nullptr,context.isDarkTheme))context.setDarkTheme(); if(ImGui::MenuItem("Light",nullptr,context.isLightTheme))context.setLightTheme(); ImGui::EndMenu();
 }
 if(ImGui::BeginMenu("Window")) {
  if(ImGui::MenuItem("Reset Layout"))context.resetDockLayoutRequested=true; ImGui::Separator();
  ImGui::MenuItem("Console",nullptr,&context.consoleOpen); ImGui::MenuItem("Documentation Center","F1",&context.showDocumentationCenter); ImGui::MenuItem("Code Relationship Graph",nullptr,&context.showCodeRelationshipGraph);
  if(ImGui::MenuItem("Script Source Editor",nullptr,context.showScriptSourceEditor)){if(context.showScriptSourceEditor&&context.scriptSourceDirty)context.closeScriptEditorWarning();else context.showScriptSourceEditor=!context.showScriptSourceEditor;} ImGui::EndMenu();
 }
 if(ImGui::BeginMenu("Help")) { if(ImGui::MenuItem("Documentation Center","F1"))context.showDocumentationCenter=true; if(ImGui::MenuItem("Editor Workspace Help"))context.openWorkspaceHelp(); if(ImGui::MenuItem("Component Help"))context.openComponentHelp(); ImGui::EndMenu(); }
 if(ImGui::BeginMenu("Assets")) { if(ImGui::MenuItem("Refresh Asset Browser"))context.refreshAssets(); ImGui::EndMenu(); }
 ImGui::EndMainMenuBar();
 if(openNewProjectPopup)ImGui::OpenPopup("Create New Project"); if(openExportPopup)ImGui::OpenPopup("Export Windows Game");
}
} // namespace ember
