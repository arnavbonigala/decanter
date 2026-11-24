#include "host.h"
#include <string.h>
#include "steam_gen.h"

typedef struct { uint8_t b[2]; } y0s_b2;
typedef struct { uint8_t b[12]; } y0s_b12;
typedef struct { uint8_t b[13]; } y0s_b13;
typedef struct { uint8_t b[20]; } y0s_b20;
typedef struct { uint8_t b[40]; } y0s_b40;
const int y0s_cb_run1 = 1, y0s_cb_run3 = 0, y0s_cb_size = 2;
const uint16_t y0s_cbmsg[2][5] = { {0, 4, 8, 16, 24}, {0, 4, 8, 16, 20} };
static const y0s_span sp_1[] = { {0, 0, 4}, {8, 4, 12} };
static const y0s_span sp_2[] = { {0, 0, 4}, {8, 4, 16} };
static const y0s_span sp_13[] = { {0, 0, 4}, {8, 4, 8} };
static const y0s_span sp_14[] = { {0, 0, 4}, {8, 4, 9} };
static const y0s_span sp_15[] = { {0, 0, 4}, {8, 4, 8} };
static const y0s_span sp_18[] = { {0, 0, 4}, {8, 4, 12} };
static const y0s_span sp_21[] = { {0, 0, 4}, {8, 4, 8} };
static const y0s_span sp_26[] = { {0, 0, 4}, {8, 4, 32} };
static const y0s_span sp_34[] = { {0, 0, 137} };
static const y0s_span sp_41[] = { {0, 0, 9}, {12, 12, 6}, {24, 20, 12} };
static const y0s_span sp_55[] = { {0, 0, 4}, {8, 4, 144} };
static const y0s_span sp_61[] = { {0, 0, 12} };
static const y0s_span sp_62[] = { {0, 0, 12} };
static const y0s_span sp_66[] = { {0, 0, 4}, {8, 4, 8} };
static const y0s_span sp_68[] = { {0, 0, 4}, {8, 4, 16} };
static const y0s_span sp_69[] = { {0, 0, 4}, {8, 4, 16} };
static const y0s_span sp_72[] = { {0, 0, 4}, {8, 4, 8} };
static const y0s_span sp_73[] = { {0, 0, 4}, {8, 4, 8} };
static const y0s_span sp_74[] = { {0, 0, 12}, {16, 12, 10} };
static const y0s_span sp_75[] = { {0, 0, 4}, {8, 4, 48} };
static const y0s_span sp_76[] = { {0, 0, 4}, {8, 4, 28} };
static const y0s_span sp_77[] = { {0, 0, 4}, {8, 4, 8} };
static const y0s_span sp_80[] = { {0, 0, 4}, {8, 4, 8} };
static const y0s_span sp_81[] = { {0, 0, 4}, {8, 4, 25} };
static const y0s_span sp_82[] = { {0, 0, 4}, {8, 4, 8} };
static const y0s_span sp_83[] = { {0, 0, 4}, {8, 4, 17}, {32, 24, 9} };
static const y0s_span sp_84[] = { {0, 0, 4}, {8, 4, 8} };
static const y0s_span sp_86[] = { {0, 0, 4}, {8, 4, 9}, {20, 16, 8} };
static const y0s_span sp_87[] = { {0, 0, 4}, {8, 4, 16} };
static const y0s_span sp_88[] = { {0, 0, 4}, {8, 4, 8} };
static const y0s_span sp_95[] = { {0, 0, 4}, {8, 4, 8} };
static const y0s_span sp_97[] = { {0, 0, 4}, {8, 4, 272} };
static const y0s_span sp_98[] = { {0, 0, 20}, {24, 20, 8} };
static const y0s_span sp_99[] = { {0, 0, 9} };
static const y0s_span sp_100[] = { {0, 0, 1}, {8, 4, 13}, {24, 20, 8} };
static const y0s_span sp_101[] = { {0, 0, 20} };
static const y0s_span sp_102[] = { {0, 0, 4}, {8, 4, 8} };
static const y0s_span sp_105[] = { {0, 0, 28} };
static const y0s_span sp_106[] = { {0, 0, 4}, {8, 4, 8} };
static const y0s_span sp_107[] = { {0, 0, 17} };
static const y0s_span sp_108[] = { {0, 0, 13}, {16, 16, 4} };
static const y0s_span sp_111[] = { {0, 0, 17} };
static const y0s_span sp_116[] = { {0, 0, 4}, {8, 4, 9} };
static const y0s_span sp_137[] = { {0, 0, 12}, {16, 12, 8} };
static const y0s_span sp_139[] = { {0, 0, 12} };
static const y0s_span sp_141[] = { {0, 0, 4}, {8, 4, 8} };
static const y0s_span sp_142[] = { {0, 0, 4}, {8, 4, 276}, {288, 280, 8} };
static const y0s_span sp_144[] = { {0, 0, 12}, {16, 12, 400} };
static const y0s_span sp_145[] = { {0, 0, 12}, {16, 12, 400} };
static const y0s_span sp_146[] = { {0, 0, 12}, {16, 12, 600} };
static const y0s_span sp_147[] = { {0, 0, 12}, {16, 12, 608} };
static const y0s_span sp_148[] = { {0, 0, 20} };
static const y0s_span sp_149[] = { {0, 0, 4}, {8, 4, 268} };
static const y0s_span sp_151[] = { {0, 0, 4}, {8, 4, 8145}, {8160, 8152, 1323}, {9484, 9476, 269} };
static const y0s_span sp_152[] = { {0, 0, 4}, {8, 4, 24} };
static const y0s_span sp_154[] = { {0, 0, 9} };
static const y0s_span sp_155[] = { {0, 0, 4}, {8, 4, 9} };
static const y0s_span sp_156[] = { {0, 0, 12} };
static const y0s_span sp_157[] = { {0, 0, 12} };
static const y0s_span sp_158[] = { {0, 0, 12} };
static const y0s_span sp_159[] = { {0, 0, 12}, {16, 12, 8} };
static const y0s_span sp_160[] = { {0, 0, 4}, {8, 4, 12} };
static const y0s_span sp_161[] = { {0, 0, 4}, {8, 4, 8} };
static const y0s_span sp_162[] = { {0, 0, 4}, {8, 4, 8} };
static const y0s_span sp_163[] = { {0, 0, 4}, {8, 4, 9} };
static const y0s_span sp_164[] = { {0, 0, 4}, {8, 4, 8} };
static const y0s_span sp_165[] = { {0, 0, 4}, {8, 4, 12} };
static const y0s_span sp_166[] = { {0, 0, 4}, {8, 4, 12} };
static const y0s_span sp_167[] = { {0, 0, 4}, {8, 4, 16} };
static const y0s_span sp_168[] = { {0, 0, 4}, {8, 4, 16} };
static const y0s_span sp_169[] = { {0, 0, 4}, {8, 4, 8} };
static const y0s_span sp_170[] = { {0, 0, 4}, {8, 4, 44}, {56, 48, 8} };
static const y0s_span sp_174[] = { {0, 0, 36} };
static const y0s_span sp_185[] = { {0, 0, 4}, {8, 4, 26} };
static const y0s_span sp_188[] = { {0, 0, 4}, {8, 4, 20} };
static const y0s_span sp_194[] = { {0, 0, 4}, {8, 4, 16} };
static const y0s_span sp_200[] = { {0, 0, 4}, {8, 4, 700} };
static const y0s_span sp_209[] = { {0, 0, 12} };
static const y0s_span sp_211[] = { {0, 0, 4}, {8, 4, 8} };
static const y0s_span sp_220[] = { {0, 0, 8153}, {8160, 8156, 1052}, {9216, 9208, 556} };
static const y0s_span sp_222[] = { {0, 0, 8153}, {8160, 8156, 1052}, {9216, 9208, 556}, {9776, 9764, 1} };
static const y0s_span sp_226[] = { {0, 0, 4}, {8, 4, 16} };
static const y0s_span sp_230[] = { {0, 0, 137}, {140, 140, 8} };
static const y0s_span sp_232[] = { {0, 0, 20} };
static const y0s_span sp_233[] = { {0, 0, 12} };
const y0s_layout y0s_layouts[] = {
    { "ActiveBeaconsUpdated_t", 1, 1, NULL, 0 },
    { "AddAppDependencyResult_t", 24, 16, sp_1, sizeof sp_1 / sizeof *sp_1 },
    { "AddUGCDependencyResult_t", 24, 20, sp_2, sizeof sp_2 / sizeof *sp_2 },
    { "AppProofOfPurchaseKeyResponse_t", 252, 252, NULL, 0 },
    { "AppResumingFromSuspend_t", 1, 1, NULL, 0 },
    { "AssociateWithClanResult_t", 4, 4, NULL, 0 },
    { "AvailableBeaconLocationsUpdated_t", 1, 1, NULL, 0 },
    { "AvatarImageLoaded_t", 20, 20, NULL, 0 },
    { "ChangeNumOpenSlotsCallback_t", 4, 4, NULL, 0 },
    { "CheckFileSignature_t", 4, 4, NULL, 0 },
    { "ClanOfficerListResponse_t", 16, 16, NULL, 0 },
    { "ClientGameServerDeny_t", 16, 16, NULL, 0 },
    { "ComputeNewPlayerCompatibilityResult_t", 24, 24, NULL, 0 },
    { "CreateBeaconCallback_t", 16, 12, sp_13, sizeof sp_13 / sizeof *sp_13 },
    { "CreateItemResult_t", 24, 16, sp_14, sizeof sp_14 / sizeof *sp_14 },
    { "DeleteItemResult_t", 16, 12, sp_15, sizeof sp_15 / sizeof *sp_15 },
    { "DlcInstalled_t", 4, 4, NULL, 0 },
    { "DownloadClanActivityCountsResult_t", 1, 1, NULL, 0 },
    { "DownloadItemResult_t", 24, 16, sp_18, sizeof sp_18 / sizeof *sp_18 },
    { "DurationControl_t", 32, 32, NULL, 0 },
    { "EncryptedAppTicketResponse_t", 4, 4, NULL, 0 },
    { "EndGameResultCallback_t", 16, 12, sp_21, sizeof sp_21 / sizeof *sp_21 },
    { "EquippedProfileItemsChanged_t", 8, 8, NULL, 0 },
    { "EquippedProfileItems_t", 20, 20, NULL, 0 },
    { "FavoritesListAccountsUpdated_t", 4, 4, NULL, 0 },
    { "FavoritesListChanged_t", 28, 28, NULL, 0 },
    { "FileDetailsResult_t", 40, 36, sp_26, sizeof sp_26 / sizeof *sp_26 },
    { "FilterTextDictionaryChanged_t", 4, 4, NULL, 0 },
    { "FloatingGamepadTextInputDismissed_t", 1, 1, NULL, 0 },
    { "FriendGameInfo_t", 24, 24, NULL, 0 },
    { "FriendRichPresenceUpdate_t", 12, 12, NULL, 0 },
    { "FriendsEnumerateFollowingList_t", 412, 412, NULL, 0 },
    { "FriendsGetFollowerCount_t", 16, 16, NULL, 0 },
    { "FriendsIsFollowing_t", 16, 16, NULL, 0 },
    { "GSClientAchievementStatus_t", 144, 140, sp_34, sizeof sp_34 / sizeof *sp_34 },
    { "GSClientApprove_t", 16, 16, NULL, 0 },
    { "GSClientDeny_t", 140, 140, NULL, 0 },
    { "GSClientGroupStatus_t", 18, 18, NULL, 0 },
    { "GSClientKick_t", 12, 12, NULL, 0 },
    { "GSGameplayStats_t", 16, 16, NULL, 0 },
    { "GSPolicyResponse_t", 1, 1, NULL, 0 },
    { "GSReputation_t", 40, 32, sp_41, sizeof sp_41 / sizeof *sp_41 },
    { "GSStatsReceived_t", 12, 12, NULL, 0 },
    { "GSStatsStored_t", 12, 12, NULL, 0 },
    { "GSStatsUnloaded_t", 8, 8, NULL, 0 },
    { "GameConnectedChatJoin_t", 16, 16, NULL, 0 },
    { "GameConnectedChatLeave_t", 18, 18, NULL, 0 },
    { "GameConnectedClanChatMsg_t", 20, 20, NULL, 0 },
    { "GameConnectedFriendChatMsg_t", 12, 12, NULL, 0 },
    { "GameLobbyJoinRequested_t", 16, 16, NULL, 0 },
    { "GameOverlayActivated_t", 8, 8, NULL, 0 },
    { "GameRichPresenceJoinRequested_t", 264, 264, NULL, 0 },
    { "GameServerChangeRequested_t", 128, 128, NULL, 0 },
    { "GameWebCallback_t", 256, 256, NULL, 0 },
    { "GamepadTextInputDismissed_t", 12, 12, NULL, 0 },
    { "GetAppDependenciesResult_t", 152, 148, sp_55, sizeof sp_55 / sizeof *sp_55 },
    { "GetAuthSessionTicketResponse_t", 8, 8, NULL, 0 },
    { "GetOPFSettingsResult_t", 8, 8, NULL, 0 },
    { "GetTicketForWebApiResponse_t", 2572, 2572, NULL, 0 },
    { "GetUserItemVoteResult_t", 16, 16, NULL, 0 },
    { "GetVideoURLResult_t", 264, 264, NULL, 0 },
    { "GlobalAchievementPercentagesReady_t", 16, 12, sp_61, sizeof sp_61 / sizeof *sp_61 },
    { "GlobalStatsReceived_t", 16, 12, sp_62, sizeof sp_62 / sizeof *sp_62 },
    { "HTML_BrowserReady_t", 4, 4, NULL, 0 },
    { "HTML_BrowserRestarted_t", 8, 8, NULL, 0 },
    { "HTML_CanGoBackAndForward_t", 8, 8, NULL, 0 },
    { "HTML_ChangedTitle_t", 16, 12, sp_66, sizeof sp_66 / sizeof *sp_66 },
    { "HTML_CloseBrowser_t", 4, 4, NULL, 0 },
    { "HTML_FileOpenDialog_t", 24, 20, sp_68, sizeof sp_68 / sizeof *sp_68 },
    { "HTML_FinishedRequest_t", 24, 20, sp_69, sizeof sp_69 / sizeof *sp_69 },
    { "HTML_HideToolTip_t", 4, 4, NULL, 0 },
    { "HTML_HorizontalScroll_t", 24, 24, NULL, 0 },
    { "HTML_JSAlert_t", 16, 12, sp_72, sizeof sp_72 / sizeof *sp_72 },
    { "HTML_JSConfirm_t", 16, 12, sp_73, sizeof sp_73 / sizeof *sp_73 },
    { "HTML_LinkAtPosition_t", 32, 24, sp_74, sizeof sp_74 / sizeof *sp_74 },
    { "HTML_NeedsPaint_t", 56, 52, sp_75, sizeof sp_75 / sizeof *sp_75 },
    { "HTML_NewWindow_t", 40, 32, sp_76, sizeof sp_76 / sizeof *sp_76 },
    { "HTML_OpenLinkInNewTab_t", 16, 12, sp_77, sizeof sp_77 / sizeof *sp_77 },
    { "HTML_SearchResults_t", 12, 12, NULL, 0 },
    { "HTML_SetCursor_t", 8, 8, NULL, 0 },
    { "HTML_ShowToolTip_t", 16, 12, sp_80, sizeof sp_80 / sizeof *sp_80 },
    { "HTML_StartRequest_t", 40, 32, sp_81, sizeof sp_81 / sizeof *sp_81 },
    { "HTML_StatusText_t", 16, 12, sp_82, sizeof sp_82 / sizeof *sp_82 },
    { "HTML_URLChanged_t", 48, 36, sp_83, sizeof sp_83 / sizeof *sp_83 },
    { "HTML_UpdateToolTip_t", 16, 12, sp_84, sizeof sp_84 / sizeof *sp_84 },
    { "HTML_VerticalScroll_t", 24, 24, NULL, 0 },
    { "HTTPRequestCompleted_t", 32, 24, sp_86, sizeof sp_86 / sizeof *sp_86 },
    { "HTTPRequestDataReceived_t", 24, 20, sp_87, sizeof sp_87 / sizeof *sp_87 },
    { "HTTPRequestHeadersReceived_t", 16, 12, sp_88, sizeof sp_88 / sizeof *sp_88 },
    { "IPCFailure_t", 1, 1, NULL, 0 },
    { "IPCountry_t", 1, 1, NULL, 0 },
    { "InputAnalogActionData_t", 13, 13, NULL, 0 },
    { "InputDigitalActionData_t", 2, 2, NULL, 0 },
    { "InputMotionDataV2_t", 72, 72, NULL, 0 },
    { "InputMotionData_t", 40, 40, NULL, 0 },
    { "ItemInstalled_t", 16, 12, sp_95, sizeof sp_95 / sizeof *sp_95 },
    { "JoinClanChatRoomCompletionResult_t", 12, 12, NULL, 0 },
    { "JoinPartyCallback_t", 280, 276, sp_97, sizeof sp_97 / sizeof *sp_97 },
    { "LeaderboardEntry_t", 32, 28, sp_98, sizeof sp_98 / sizeof *sp_98 },
    { "LeaderboardFindResult_t", 16, 12, sp_99, sizeof sp_99 / sizeof *sp_99 },
    { "LeaderboardScoreUploaded_t", 32, 28, sp_100, sizeof sp_100 / sizeof *sp_100 },
    { "LeaderboardScoresDownloaded_t", 24, 20, sp_101, sizeof sp_101 / sizeof *sp_101 },
    { "LeaderboardUGCSet_t", 16, 12, sp_102, sizeof sp_102 / sizeof *sp_102 },
    { "LicensesUpdated_t", 1, 1, NULL, 0 },
    { "LobbyChatMsg_t", 24, 24, NULL, 0 },
    { "LobbyChatUpdate_t", 32, 28, sp_105, sizeof sp_105 / sizeof *sp_105 },
    { "LobbyCreated_t", 16, 12, sp_106, sizeof sp_106 / sizeof *sp_106 },
    { "LobbyDataUpdate_t", 24, 20, sp_107, sizeof sp_107 / sizeof *sp_107 },
    { "LobbyEnter_t", 24, 20, sp_108, sizeof sp_108 / sizeof *sp_108 },
    { "LobbyGameCreated_t", 24, 24, NULL, 0 },
    { "LobbyInvite_t", 24, 24, NULL, 0 },
    { "LobbyKicked_t", 24, 20, sp_111, sizeof sp_111 / sizeof *sp_111 },
    { "LobbyMatchList_t", 4, 4, NULL, 0 },
    { "LowBatteryPower_t", 1, 1, NULL, 0 },
    { "MarketEligibilityResponse_t", 20, 20, NULL, 0 },
    { "MatchMakingKeyValuePair_t", 512, 512, NULL, 0 },
    { "MicroTxnAuthorizationResponse_t", 24, 16, sp_116, sizeof sp_116 / sizeof *sp_116 },
    { "MusicPlayerRemoteToFront_t", 1, 1, NULL, 0 },
    { "MusicPlayerRemoteWillActivate_t", 1, 1, NULL, 0 },
    { "MusicPlayerRemoteWillDeactivate_t", 1, 1, NULL, 0 },
    { "MusicPlayerSelectsPlaylistEntry_t", 4, 4, NULL, 0 },
    { "MusicPlayerSelectsQueueEntry_t", 4, 4, NULL, 0 },
    { "MusicPlayerWantsLooped_t", 1, 1, NULL, 0 },
    { "MusicPlayerWantsPause_t", 1, 1, NULL, 0 },
    { "MusicPlayerWantsPlayNext_t", 1, 1, NULL, 0 },
    { "MusicPlayerWantsPlayPrevious_t", 1, 1, NULL, 0 },
    { "MusicPlayerWantsPlay_t", 1, 1, NULL, 0 },
    { "MusicPlayerWantsPlayingRepeatStatus_t", 4, 4, NULL, 0 },
    { "MusicPlayerWantsShuffled_t", 1, 1, NULL, 0 },
    { "MusicPlayerWantsVolume_t", 4, 4, NULL, 0 },
    { "MusicPlayerWillQuit_t", 1, 1, NULL, 0 },
    { "NewUrlLaunchParameters_t", 1, 1, NULL, 0 },
    { "NumberOfCurrentPlayers_t", 8, 8, NULL, 0 },
    { "OverlayBrowserProtocolNavigation_t", 1024, 1024, NULL, 0 },
    { "P2PSessionConnectFail_t", 9, 9, NULL, 0 },
    { "P2PSessionRequest_t", 8, 8, NULL, 0 },
    { "P2PSessionState_t", 20, 20, NULL, 0 },
    { "PS3TrophiesInstalled_t", 24, 20, sp_137, sizeof sp_137 / sizeof *sp_137 },
    { "PSNGameBootInviteResult_t", 9, 9, NULL, 0 },
    { "PersonaStateChange_t", 16, 12, sp_139, sizeof sp_139 / sizeof *sp_139 },
    { "PlaybackStatusHasChanged_t", 1, 1, NULL, 0 },
    { "RemoteStorageDeletePublishedFileResult_t", 16, 12, sp_141, sizeof sp_141 / sizeof *sp_141 },
    { "RemoteStorageDownloadUGCResult_t", 296, 288, sp_142, sizeof sp_142 / sizeof *sp_142 },
    { "RemoteStorageEnumeratePublishedFilesByUserActionResult_t", 616, 616, NULL, 0 },
    { "RemoteStorageEnumerateUserPublishedFilesResult_t", 416, 412, sp_144, sizeof sp_144 / sizeof *sp_144 },
    { "RemoteStorageEnumerateUserSharedWorkshopFilesResult_t", 416, 412, sp_145, sizeof sp_145 / sizeof *sp_145 },
    { "RemoteStorageEnumerateUserSubscribedFilesResult_t", 616, 612, sp_146, sizeof sp_146 / sizeof *sp_146 },
    { "RemoteStorageEnumerateWorkshopFilesResult_t", 624, 620, sp_147, sizeof sp_147 / sizeof *sp_147 },
    { "RemoteStorageFileReadAsyncComplete_t", 24, 20, sp_148, sizeof sp_148 / sizeof *sp_148 },
    { "RemoteStorageFileShareResult_t", 280, 272, sp_149, sizeof sp_149 / sizeof *sp_149 },
    { "RemoteStorageFileWriteAsyncComplete_t", 4, 4, NULL, 0 },
    { "RemoteStorageGetPublishedFileDetailsResult_t", 9760, 9748, sp_151, sizeof sp_151 / sizeof *sp_151 },
    { "RemoteStorageGetPublishedItemVoteDetailsResult_t", 32, 28, sp_152, sizeof sp_152 / sizeof *sp_152 },
    { "RemoteStorageLocalFileChange_t", 1, 1, NULL, 0 },
    { "RemoteStoragePublishFileProgress_t", 16, 12, sp_154, sizeof sp_154 / sizeof *sp_154 },
    { "RemoteStoragePublishFileResult_t", 24, 16, sp_155, sizeof sp_155 / sizeof *sp_155 },
    { "RemoteStoragePublishedFileDeleted_t", 16, 12, sp_156, sizeof sp_156 / sizeof *sp_156 },
    { "RemoteStoragePublishedFileSubscribed_t", 16, 12, sp_157, sizeof sp_157 / sizeof *sp_157 },
    { "RemoteStoragePublishedFileUnsubscribed_t", 16, 12, sp_158, sizeof sp_158 / sizeof *sp_158 },
    { "RemoteStoragePublishedFileUpdated_t", 24, 20, sp_159, sizeof sp_159 / sizeof *sp_159 },
    { "RemoteStorageSetUserPublishedFileActionResult_t", 24, 16, sp_160, sizeof sp_160 / sizeof *sp_160 },
    { "RemoteStorageSubscribePublishedFileResult_t", 16, 12, sp_161, sizeof sp_161 / sizeof *sp_161 },
    { "RemoteStorageUnsubscribePublishedFileResult_t", 16, 12, sp_162, sizeof sp_162 / sizeof *sp_162 },
    { "RemoteStorageUpdatePublishedFileResult_t", 24, 16, sp_163, sizeof sp_163 / sizeof *sp_163 },
    { "RemoteStorageUpdateUserPublishedItemVoteResult_t", 16, 12, sp_164, sizeof sp_164 / sizeof *sp_164 },
    { "RemoteStorageUserVoteDetails_t", 24, 16, sp_165, sizeof sp_165 / sizeof *sp_165 },
    { "RemoveAppDependencyResult_t", 24, 16, sp_166, sizeof sp_166 / sizeof *sp_166 },
    { "RemoveUGCDependencyResult_t", 24, 20, sp_167, sizeof sp_167 / sizeof *sp_167 },
    { "RequestPlayersForGameFinalResultCallback_t", 24, 20, sp_168, sizeof sp_168 / sizeof *sp_168 },
    { "RequestPlayersForGameProgressCallback_t", 16, 12, sp_169, sizeof sp_169 / sizeof *sp_169 },
    { "RequestPlayersForGameResultCallback_t", 64, 56, sp_170, sizeof sp_170 / sizeof *sp_170 },
    { "ReservationNotificationCallback_t", 16, 16, NULL, 0 },
    { "ScreenshotReady_t", 8, 8, NULL, 0 },
    { "ScreenshotRequested_t", 1, 1, NULL, 0 },
    { "SearchForGameProgressCallback_t", 40, 36, sp_174, sizeof sp_174 / sizeof *sp_174 },
    { "SearchForGameResultCallback_t", 32, 32, NULL, 0 },
    { "SetPersonaNameResponse_t", 8, 8, NULL, 0 },
    { "SetUserItemVoteResult_t", 16, 16, NULL, 0 },
    { "SocketStatusCallback_t", 20, 20, NULL, 0 },
    { "StartPlaytimeTrackingResult_t", 4, 4, NULL, 0 },
    { "SteamAPICallCompleted_t", 16, 16, NULL, 0 },
    { "SteamAppInstalled_t", 8, 8, NULL, 0 },
    { "SteamAppUninstalled_t", 8, 8, NULL, 0 },
    { "SteamIPAddress_t", 20, 20, NULL, 0 },
    { "SteamInputActionEvent_t", 33, 33, NULL, 0 },
    { "SteamInputConfigurationLoaded_t", 40, 32, sp_185, sizeof sp_185 / sizeof *sp_185 },
    { "SteamInputDeviceConnected_t", 8, 8, NULL, 0 },
    { "SteamInputDeviceDisconnected_t", 8, 8, NULL, 0 },
    { "SteamInputGamepadSlotChange_t", 32, 24, sp_188, sizeof sp_188 / sizeof *sp_188 },
    { "SteamInventoryDefinitionUpdate_t", 1, 1, NULL, 0 },
    { "SteamInventoryEligiblePromoItemDefIDs_t", 20, 20, NULL, 0 },
    { "SteamInventoryFullUpdate_t", 4, 4, NULL, 0 },
    { "SteamInventoryRequestPricesResult_t", 8, 8, NULL, 0 },
    { "SteamInventoryResultReady_t", 8, 8, NULL, 0 },
    { "SteamInventoryStartPurchaseResult_t", 24, 20, sp_194, sizeof sp_194 / sizeof *sp_194 },
    { "SteamItemDetails_t", 16, 16, NULL, 0 },
    { "SteamNetAuthenticationStatus_t", 260, 260, NULL, 0 },
    { "SteamNetConnectionInfo_t", 696, 696, NULL, 0 },
    { "SteamNetConnectionRealTimeLaneStatus_t", 64, 64, NULL, 0 },
    { "SteamNetConnectionRealTimeStatus_t", 120, 120, NULL, 0 },
    { "SteamNetConnectionStatusChangedCallback_t", 712, 704, sp_200, sizeof sp_200 / sizeof *sp_200 },
    { "SteamNetworkPingLocation_t", 512, 512, NULL, 0 },
    { "SteamNetworkingConfigValue_t", 16, 16, NULL, 0 },
    { "SteamNetworkingFakeIPResult_t", 160, 160, NULL, 0 },
    { "SteamNetworkingIPAddr", 18, 18, NULL, 0 },
    { "SteamNetworkingIdentity", 136, 136, NULL, 0 },
    { "SteamNetworkingMessage_t", 216, 216, NULL, 0 },
    { "SteamNetworkingMessagesSessionFailed_t", 696, 696, NULL, 0 },
    { "SteamNetworkingMessagesSessionRequest_t", 136, 136, NULL, 0 },
    { "SteamParamStringArray_t", 16, 12, sp_209, sizeof sp_209 / sizeof *sp_209 },
    { "SteamParentalSettingsChanged_t", 1, 1, NULL, 0 },
    { "SteamPartyBeaconLocation_t", 16, 12, sp_211, sizeof sp_211 / sizeof *sp_211 },
    { "SteamRelayNetworkStatus_t", 272, 272, NULL, 0 },
    { "SteamRemotePlaySessionConnected_t", 4, 4, NULL, 0 },
    { "SteamRemotePlaySessionDisconnected_t", 4, 4, NULL, 0 },
    { "SteamRemotePlayTogetherGuestInvite_t", 1024, 1024, NULL, 0 },
    { "SteamServerConnectFailure_t", 8, 8, NULL, 0 },
    { "SteamServersConnected_t", 1, 1, NULL, 0 },
    { "SteamServersDisconnected_t", 4, 4, NULL, 0 },
    { "SteamShutdown_t", 1, 1, NULL, 0 },
    { "SteamUGCDetails_t", 9776, 9764, sp_220, sizeof sp_220 / sizeof *sp_220 },
    { "SteamUGCQueryCompleted_t", 280, 280, NULL, 0 },
    { "SteamUGCRequestUGCDetailsResult_t", 9784, 9768, sp_222, sizeof sp_222 / sizeof *sp_222 },
    { "StopPlaytimeTrackingResult_t", 4, 4, NULL, 0 },
    { "StoreAuthURLResponse_t", 512, 512, NULL, 0 },
    { "SubmitItemUpdateResult_t", 16, 16, NULL, 0 },
    { "SubmitPlayerResultResultCallback_t", 24, 20, sp_226, sizeof sp_226 / sizeof *sp_226 },
    { "TimedTrialStatus_t", 16, 16, NULL, 0 },
    { "UnreadChatMessagesChanged_t", 1, 1, NULL, 0 },
    { "UserAchievementIconFetched_t", 144, 144, NULL, 0 },
    { "UserAchievementStored_t", 152, 148, sp_230, sizeof sp_230 / sizeof *sp_230 },
    { "UserFavoriteItemsListChanged_t", 16, 16, NULL, 0 },
    { "UserStatsReceived_t", 24, 20, sp_232, sizeof sp_232 / sizeof *sp_232 },
    { "UserStatsStored_t", 16, 12, sp_233, sizeof sp_233 / sizeof *sp_233 },
    { "UserStatsUnloaded_t", 8, 8, NULL, 0 },
    { "UserSubscribedItemsListChanged_t", 4, 4, NULL, 0 },
    { "ValidateAuthTicketResponse_t", 20, 20, NULL, 0 },
    { "VolumeHasChanged_t", 4, 4, NULL, 0 },
    { "WorkshopEULAStatus_t", 20, 20, NULL, 0 },
    { "gameserveritem_t", 372, 372, NULL, 0 },
    { "servernetadr_t", 8, 8, NULL, 0 },
};
const int y0s_nlayouts = 241;
const y0s_callback y0s_callbacks[] = {
    { 101, 217 },
    { 102, 216 },
    { 103, 218 },
    { 113, 11 },
    { 115, 40 },
    { 117, 89 },
    { 125, 103 },
    { 143, 236 },
    { 152, 116 },
    { 154, 20 },
    { 163, 56 },
    { 164, 53 },
    { 165, 224 },
    { 166, 114 },
    { 167, 19 },
    { 168, 58 },
    { 201, 35 },
    { 202, 36 },
    { 203, 38 },
    { 206, 34 },
    { 207, 39 },
    { 208, 37 },
    { 209, 41 },
    { 210, 5 },
    { 211, 12 },
    { 304, 139 },
    { 331, 50 },
    { 332, 52 },
    { 333, 49 },
    { 334, 7 },
    { 335, 10 },
    { 336, 30 },
    { 337, 51 },
    { 338, 47 },
    { 339, 45 },
    { 340, 46 },
    { 341, 17 },
    { 342, 96 },
    { 343, 48 },
    { 344, 32 },
    { 345, 33 },
    { 346, 31 },
    { 347, 176 },
    { 348, 228 },
    { 349, 133 },
    { 350, 22 },
    { 351, 23 },
    { 502, 25 },
    { 503, 110 },
    { 504, 108 },
    { 505, 107 },
    { 506, 105 },
    { 507, 104 },
    { 509, 109 },
    { 510, 112 },
    { 512, 111 },
    { 513, 106 },
    { 515, 138 },
    { 516, 24 },
    { 701, 90 },
    { 702, 113 },
    { 703, 180 },
    { 704, 219 },
    { 705, 9 },
    { 714, 54 },
    { 736, 4 },
    { 738, 28 },
    { 739, 27 },
    { 1005, 16 },
    { 1014, 131 },
    { 1021, 3 },
    { 1023, 26 },
    { 1030, 227 },
    { 1101, 232 },
    { 1102, 233 },
    { 1103, 230 },
    { 1104, 99 },
    { 1105, 101 },
    { 1106, 100 },
    { 1107, 132 },
    { 1108, 234 },
    { 1108, 44 },
    { 1109, 229 },
    { 1110, 61 },
    { 1111, 102 },
    { 1112, 137 },
    { 1112, 62 },
    { 1201, 178 },
    { 1202, 135 },
    { 1203, 134 },
    { 1221, 200 },
    { 1222, 196 },
    { 1223, 203 },
    { 1251, 208 },
    { 1252, 207 },
    { 1281, 212 },
    { 1307, 149 },
    { 1309, 155 },
    { 1311, 141 },
    { 1312, 144 },
    { 1313, 161 },
    { 1314, 146 },
    { 1315, 162 },
    { 1316, 163 },
    { 1317, 142 },
    { 1318, 151 },
    { 1319, 147 },
    { 1320, 152 },
    { 1321, 157 },
    { 1322, 158 },
    { 1323, 156 },
    { 1324, 164 },
    { 1325, 165 },
    { 1326, 145 },
    { 1327, 160 },
    { 1328, 143 },
    { 1329, 154 },
    { 1330, 159 },
    { 1331, 150 },
    { 1332, 148 },
    { 1333, 153 },
    { 1800, 42 },
    { 1801, 43 },
    { 2101, 86 },
    { 2102, 88 },
    { 2103, 87 },
    { 2301, 172 },
    { 2302, 173 },
    { 2801, 186 },
    { 2802, 187 },
    { 2803, 185 },
    { 2804, 188 },
    { 3401, 221 },
    { 3402, 222 },
    { 3403, 14 },
    { 3404, 225 },
    { 3405, 95 },
    { 3406, 18 },
    { 3407, 231 },
    { 3408, 177 },
    { 3409, 59 },
    { 3410, 179 },
    { 3411, 223 },
    { 3412, 2 },
    { 3413, 167 },
    { 3414, 1 },
    { 3415, 166 },
    { 3416, 55 },
    { 3417, 15 },
    { 3418, 235 },
    { 3420, 238 },
    { 3901, 181 },
    { 3902, 182 },
    { 4001, 140 },
    { 4002, 237 },
    { 4011, 129 },
    { 4012, 121 },
    { 4013, 120 },
    { 4101, 118 },
    { 4102, 119 },
    { 4103, 117 },
    { 4104, 130 },
    { 4105, 126 },
    { 4106, 123 },
    { 4107, 125 },
    { 4108, 124 },
    { 4109, 128 },
    { 4110, 122 },
    { 4114, 127 },
    { 4501, 63 },
    { 4502, 75 },
    { 4503, 81 },
    { 4504, 67 },
    { 4505, 83 },
    { 4506, 69 },
    { 4507, 77 },
    { 4508, 66 },
    { 4509, 78 },
    { 4510, 65 },
    { 4511, 71 },
    { 4512, 85 },
    { 4513, 74 },
    { 4514, 72 },
    { 4515, 73 },
    { 4516, 68 },
    { 4521, 76 },
    { 4522, 79 },
    { 4523, 82 },
    { 4524, 80 },
    { 4525, 84 },
    { 4526, 70 },
    { 4527, 64 },
    { 4611, 60 },
    { 4624, 57 },
    { 4700, 193 },
    { 4701, 191 },
    { 4702, 189 },
    { 4703, 190 },
    { 4704, 194 },
    { 4705, 192 },
    { 5001, 210 },
    { 5201, 174 },
    { 5202, 175 },
    { 5211, 169 },
    { 5212, 170 },
    { 5213, 168 },
    { 5214, 226 },
    { 5215, 21 },
    { 5301, 97 },
    { 5302, 13 },
    { 5303, 171 },
    { 5304, 8 },
    { 5305, 6 },
    { 5306, 0 },
    { 5701, 213 },
    { 5702, 214 },
    { 5703, 215 },
};
const int y0s_ncallbacks = 217;

static void sv_0_0(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t r = ((int32_t (*)(void*))y0s_vt(self, 0))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_0_0(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t r = ((int32_t (*)(void*))y0s_vt(self, 0))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_0_1(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, int32_t))y0s_vt(self, 1))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_0_1(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, int32_t))y0s_vt(self, 1))(self, a0);
    RET(c, (uint8_t)r);
}
static void sv_0_2(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, int32_t))y0s_vt(self, 2))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_0_2(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, int32_t))y0s_vt(self, 2))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_0_3(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    int32_t r = ((int32_t (*)(void*, void*, int32_t))y0s_vt(self, 3))(self, a0, a1);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_0_3(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    int32_t r = ((int32_t (*)(void*, void*, int32_t))y0s_vt(self, 3))(self, a0, a1);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_0_4(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    ((void (*)(void*, int32_t, int32_t))y0s_vt(self, 4))(self, a0, a1);
}
static void sf_0_4(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    ((void (*)(void*, int32_t, int32_t))y0s_vt(self, 4))(self, a0, a1);
}
static void sv_0_5(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* r = ((void* (*)(void*, int32_t, int32_t, void*))y0s_vt(self, 5))(self, a0, a1, a2);
    RET(c, y0s_wrap(1, r));
}
static void sf_0_5(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* r = ((void* (*)(void*, int32_t, int32_t, void*))y0s_vt(self, 5))(self, a0, a1, a2);
    RET(c, r);
}
static void sv_0_6(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* r = ((void* (*)(void*, int32_t, int32_t, void*))y0s_vt(self, 6))(self, a0, a1, a2);
    RET(c, y0s_wrap(32, r));
}
static void sf_0_6(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* r = ((void* (*)(void*, int32_t, int32_t, void*))y0s_vt(self, 6))(self, a0, a1, a2);
    RET(c, r);
}
static void sv_0_7(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    uint16_t a1 = (uint16_t)ARG(c, 2);
    ((void (*)(void*, void*, uint16_t))y0s_vt(self, 7))(self, a0, a1);
}
static void sf_0_7(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    uint16_t a1 = (uint16_t)ARG(c, 2);
    ((void (*)(void*, void*, uint16_t))y0s_vt(self, 7))(self, a0, a1);
}
static void sv_0_8(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* r = ((void* (*)(void*, int32_t, int32_t, void*))y0s_vt(self, 8))(self, a0, a1, a2);
    RET(c, y0s_wrap(2, r));
}
static void sf_0_8(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* r = ((void* (*)(void*, int32_t, int32_t, void*))y0s_vt(self, 8))(self, a0, a1, a2);
    RET(c, r);
}
static void sv_0_9(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* r = ((void* (*)(void*, int32_t, void*))y0s_vt(self, 9))(self, a0, a1);
    RET(c, y0s_wrap(3, r));
}
static void sf_0_9(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* r = ((void* (*)(void*, int32_t, void*))y0s_vt(self, 9))(self, a0, a1);
    RET(c, r);
}
static void sv_0_10(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* r = ((void* (*)(void*, int32_t, int32_t, void*))y0s_vt(self, 10))(self, a0, a1, a2);
    RET(c, y0s_wrap(4, r));
}
static void sf_0_10(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* r = ((void* (*)(void*, int32_t, int32_t, void*))y0s_vt(self, 10))(self, a0, a1, a2);
    RET(c, r);
}
static void sv_0_11(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* r = ((void* (*)(void*, int32_t, int32_t, void*))y0s_vt(self, 11))(self, a0, a1, a2);
    RET(c, y0s_wrap(9, r));
}
static void sf_0_11(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* r = ((void* (*)(void*, int32_t, int32_t, void*))y0s_vt(self, 11))(self, a0, a1, a2);
    RET(c, r);
}
static void sv_0_12(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* r = ((void* (*)(void*, int32_t, int32_t, void*))y0s_vt(self, 12))(self, a0, a1, a2);
    RET(c, y0s_wrap_ver(a2, r));
}
static void sf_0_12(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* r = ((void* (*)(void*, int32_t, int32_t, void*))y0s_vt(self, 12))(self, a0, a1, a2);
    RET(c, (uint64_t)r);
}
static void sv_0_13(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* r = ((void* (*)(void*, int32_t, int32_t, void*))y0s_vt(self, 13))(self, a0, a1, a2);
    RET(c, y0s_wrap(13, r));
}
static void sf_0_13(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* r = ((void* (*)(void*, int32_t, int32_t, void*))y0s_vt(self, 13))(self, a0, a1, a2);
    RET(c, r);
}
static void sv_0_14(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* r = ((void* (*)(void*, int32_t, int32_t, void*))y0s_vt(self, 14))(self, a0, a1, a2);
    RET(c, y0s_wrap(33, r));
}
static void sf_0_14(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* r = ((void* (*)(void*, int32_t, int32_t, void*))y0s_vt(self, 14))(self, a0, a1, a2);
    RET(c, r);
}
static void sv_0_15(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* r = ((void* (*)(void*, int32_t, int32_t, void*))y0s_vt(self, 15))(self, a0, a1, a2);
    RET(c, y0s_wrap(14, r));
}
static void sf_0_15(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* r = ((void* (*)(void*, int32_t, int32_t, void*))y0s_vt(self, 15))(self, a0, a1, a2);
    RET(c, r);
}
static void sv_0_16(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* r = ((void* (*)(void*, int32_t, int32_t, void*))y0s_vt(self, 16))(self, a0, a1, a2);
    RET(c, y0s_wrap(15, r));
}
static void sf_0_16(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* r = ((void* (*)(void*, int32_t, int32_t, void*))y0s_vt(self, 16))(self, a0, a1, a2);
    RET(c, r);
}
static void sv_0_17(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* r = ((void* (*)(void*, int32_t, int32_t, void*))y0s_vt(self, 17))(self, a0, a1, a2);
    RET(c, y0s_wrap(12, r));
}
static void sf_0_17(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* r = ((void* (*)(void*, int32_t, int32_t, void*))y0s_vt(self, 17))(self, a0, a1, a2);
    RET(c, r);
}
static void sv_0_18(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* r = ((void* (*)(void*, int32_t, int32_t, void*))y0s_vt(self, 18))(self, a0, a1, a2);
    RET(c, y0s_wrap(16, r));
}
static void sf_0_18(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* r = ((void* (*)(void*, int32_t, int32_t, void*))y0s_vt(self, 18))(self, a0, a1, a2);
    RET(c, r);
}
static void sv_0_19(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* r = ((void* (*)(void*, int32_t, int32_t, void*))y0s_vt(self, 19))(self, a0, a1, a2);
    RET(c, y0s_wrap(10, r));
}
static void sf_0_19(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* r = ((void* (*)(void*, int32_t, int32_t, void*))y0s_vt(self, 19))(self, a0, a1, a2);
    RET(c, r);
}
static void sv_0_20(y0_ctx* c) {
    void* self = y0s_self(c->rcx);
    RET(c, ((uint64_t (*)(void*))y0s_vt(self, 20))(self));
}
static void sv_0_21(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t r = ((uint32_t (*)(void*))y0s_vt(self, 21))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_0_21(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t r = ((uint32_t (*)(void*))y0s_vt(self, 21))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_0_22(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = y0s_fnptr("SteamAPIWarningMessageHook_t", "ISteamClient::SetWarningMessageHook", ARG(c, 1));
    ((void (*)(void*, void*))y0s_vt(self, 22))(self, a0);
}
static void sf_0_22(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = y0s_fnptr("SteamAPIWarningMessageHook_t", "ISteamClient::SetWarningMessageHook", ARG(c, 1));
    ((void (*)(void*, void*))y0s_vt(self, 22))(self, a0);
}
static void sv_0_23(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 23))(self);
    RET(c, (uint8_t)r);
}
static void sf_0_23(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 23))(self);
    RET(c, (uint8_t)r);
}
static void sv_0_24(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* r = ((void* (*)(void*, int32_t, int32_t, void*))y0s_vt(self, 24))(self, a0, a1, a2);
    RET(c, y0s_wrap(19, r));
}
static void sf_0_24(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* r = ((void* (*)(void*, int32_t, int32_t, void*))y0s_vt(self, 24))(self, a0, a1, a2);
    RET(c, r);
}
static void sv_0_25(y0_ctx* c) {
    y0s_warn("private method void *ISteamClient::DEPRECATED_GetISteamUnifiedMessages(HSteamUser, HSteamPipe, const char *) is not bridged, returning 0");
    RET(c, 0);
}
static void sv_0_26(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* r = ((void* (*)(void*, int32_t, int32_t, void*))y0s_vt(self, 26))(self, a0, a1, a2);
    RET(c, y0s_wrap(21, r));
}
static void sf_0_26(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* r = ((void* (*)(void*, int32_t, int32_t, void*))y0s_vt(self, 26))(self, a0, a1, a2);
    RET(c, r);
}
static void sv_0_27(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* r = ((void* (*)(void*, int32_t, int32_t, void*))y0s_vt(self, 27))(self, a0, a1, a2);
    RET(c, y0s_wrap(22, r));
}
static void sf_0_27(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* r = ((void* (*)(void*, int32_t, int32_t, void*))y0s_vt(self, 27))(self, a0, a1, a2);
    RET(c, r);
}
static void sv_0_28(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* r = ((void* (*)(void*, int32_t, int32_t, void*))y0s_vt(self, 28))(self, a0, a1, a2);
    RET(c, y0s_wrap(23, r));
}
static void sf_0_28(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* r = ((void* (*)(void*, int32_t, int32_t, void*))y0s_vt(self, 28))(self, a0, a1, a2);
    RET(c, r);
}
static void sv_0_29(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* r = ((void* (*)(void*, int32_t, int32_t, void*))y0s_vt(self, 29))(self, a0, a1, a2);
    RET(c, y0s_wrap(17, r));
}
static void sf_0_29(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* r = ((void* (*)(void*, int32_t, int32_t, void*))y0s_vt(self, 29))(self, a0, a1, a2);
    RET(c, r);
}
static void sv_0_30(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* r = ((void* (*)(void*, int32_t, int32_t, void*))y0s_vt(self, 30))(self, a0, a1, a2);
    RET(c, y0s_wrap(18, r));
}
static void sf_0_30(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* r = ((void* (*)(void*, int32_t, int32_t, void*))y0s_vt(self, 30))(self, a0, a1, a2);
    RET(c, r);
}
static void sv_0_31(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* r = ((void* (*)(void*, int32_t, int32_t, void*))y0s_vt(self, 31))(self, a0, a1, a2);
    RET(c, y0s_wrap(24, r));
}
static void sf_0_31(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* r = ((void* (*)(void*, int32_t, int32_t, void*))y0s_vt(self, 31))(self, a0, a1, a2);
    RET(c, r);
}
static void sv_0_32(y0_ctx* c) {
    y0s_warn("private method void ISteamClient::DEPRECATED_Set_SteamAPI_CPostAPIResultInProcess(void (*)()) is not bridged, returning 0");
    RET(c, 0);
}
static void sv_0_33(y0_ctx* c) {
    y0s_warn("private method void ISteamClient::DEPRECATED_Remove_SteamAPI_CPostAPIResultInProcess(void (*)()) is not bridged, returning 0");
    RET(c, 0);
}
static void sv_0_34(y0_ctx* c) {
    y0s_warn("private method void ISteamClient::Set_SteamAPI_CCheckCallbackRegisteredInProcess(SteamAPI_CheckCallbackRegistered_t) is not bridged, returning 0");
    RET(c, 0);
}
static void sv_0_35(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* r = ((void* (*)(void*, int32_t, int32_t, void*))y0s_vt(self, 35))(self, a0, a1, a2);
    RET(c, y0s_wrap(25, r));
}
static void sf_0_35(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* r = ((void* (*)(void*, int32_t, int32_t, void*))y0s_vt(self, 35))(self, a0, a1, a2);
    RET(c, r);
}
static void sv_0_36(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* r = ((void* (*)(void*, int32_t, int32_t, void*))y0s_vt(self, 36))(self, a0, a1, a2);
    RET(c, y0s_wrap(26, r));
}
static void sf_0_36(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* r = ((void* (*)(void*, int32_t, int32_t, void*))y0s_vt(self, 36))(self, a0, a1, a2);
    RET(c, r);
}
static void sv_0_37(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* r = ((void* (*)(void*, int32_t, int32_t, void*))y0s_vt(self, 37))(self, a0, a1, a2);
    RET(c, y0s_wrap(27, r));
}
static void sf_0_37(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* r = ((void* (*)(void*, int32_t, int32_t, void*))y0s_vt(self, 37))(self, a0, a1, a2);
    RET(c, r);
}
static void sv_0_38(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* r = ((void* (*)(void*, int32_t, int32_t, void*))y0s_vt(self, 38))(self, a0, a1, a2);
    RET(c, y0s_wrap(20, r));
}
static void sf_0_38(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* r = ((void* (*)(void*, int32_t, int32_t, void*))y0s_vt(self, 38))(self, a0, a1, a2);
    RET(c, r);
}
static void sv_0_39(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* r = ((void* (*)(void*, int32_t, int32_t, void*))y0s_vt(self, 39))(self, a0, a1, a2);
    RET(c, y0s_wrap(11, r));
}
static void sf_0_39(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* r = ((void* (*)(void*, int32_t, int32_t, void*))y0s_vt(self, 39))(self, a0, a1, a2);
    RET(c, r);
}
static void sv_0_40(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* r = ((void* (*)(void*, int32_t, int32_t, void*))y0s_vt(self, 40))(self, a0, a1, a2);
    RET(c, y0s_wrap(28, r));
}
static void sf_0_40(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* r = ((void* (*)(void*, int32_t, int32_t, void*))y0s_vt(self, 40))(self, a0, a1, a2);
    RET(c, r);
}
static void sv_0_41(y0_ctx* c) {
    void* self = y0s_self(c->rcx);
    RET(c, ((uint64_t (*)(void*))y0s_vt(self, 41))(self));
}
static const y0_hostfn vt_0[] = { sv_0_0, sv_0_1, sv_0_2, sv_0_3, sv_0_4, sv_0_5, sv_0_6, sv_0_7, sv_0_8, sv_0_9, sv_0_10, sv_0_11, sv_0_12, sv_0_13, sv_0_14, sv_0_15, sv_0_16, sv_0_17, sv_0_18, sv_0_19, sv_0_20, sv_0_21, sv_0_22, sv_0_23, sv_0_24, sv_0_25, sv_0_26, sv_0_27, sv_0_28, sv_0_29, sv_0_30, sv_0_31, sv_0_32, sv_0_33, sv_0_34, sv_0_35, sv_0_36, sv_0_37, sv_0_38, sv_0_39, sv_0_40, sv_0_41 };
static void sv_1_0(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t r = ((int32_t (*)(void*))y0s_vt(self, 0))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_1_0(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t r = ((int32_t (*)(void*))y0s_vt(self, 0))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_1_1(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 1))(self);
    RET(c, (uint8_t)r);
}
static void sf_1_1(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 1))(self);
    RET(c, (uint8_t)r);
}
static void sv_1_2(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t ret = ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*))y0s_vt(self, 2))(self);
    memcpy((void*)ret, &r, 8);
    RET(c, ret);
}
static void sf_1_2(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t r = ((uint64_t (*)(void*))y0s_vt(self, 2))(self);
    RET(c, r);
}
static void sv_1_3(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    uint64_t a2 = (uint64_t)ARG(c, 3);
    uint32_t a3 = (uint32_t)ARG(c, 4);
    uint16_t a4 = (uint16_t)ARG(c, 5);
    _Bool a5 = (uint8_t)ARG(c, 6) != 0;
    int32_t r = ((int32_t (*)(void*, void*, int32_t, uint64_t, uint32_t, uint16_t, _Bool))y0s_vt(self, 3))(self, a0, a1, a2, a3, a4, a5);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_1_3(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    uint64_t a2 = (uint64_t)ARG(c, 3);
    uint32_t a3 = (uint32_t)ARG(c, 4);
    uint16_t a4 = (uint16_t)ARG(c, 5);
    _Bool a5 = (uint8_t)ARG(c, 6) != 0;
    int32_t r = ((int32_t (*)(void*, void*, int32_t, uint64_t, uint32_t, uint16_t, _Bool))y0s_vt(self, 3))(self, a0, a1, a2, a3, a4, a5);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_1_4(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    uint16_t a1 = (uint16_t)ARG(c, 2);
    ((void (*)(void*, uint32_t, uint16_t))y0s_vt(self, 4))(self, a0, a1);
}
static void sf_1_4(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    uint16_t a1 = (uint16_t)ARG(c, 2);
    ((void (*)(void*, uint32_t, uint16_t))y0s_vt(self, 4))(self, a0, a1);
}
static void sv_1_5(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    ((void (*)(void*, uint64_t, int32_t, void*))y0s_vt(self, 5))(self, a0, a1, a2);
}
static void sf_1_5(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    ((void (*)(void*, uint64_t, int32_t, void*))y0s_vt(self, 5))(self, a0, a1, a2);
}
static void sv_1_6(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, void*, int32_t))y0s_vt(self, 6))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_1_6(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, void*, int32_t))y0s_vt(self, 6))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_1_7(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    ((void (*)(void*))y0s_vt(self, 7))(self);
}
static void sf_1_7(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    ((void (*)(void*))y0s_vt(self, 7))(self);
}
static void sv_1_8(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    ((void (*)(void*))y0s_vt(self, 8))(self);
}
static void sf_1_8(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    ((void (*)(void*))y0s_vt(self, 8))(self);
}
static void sv_1_9(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    int32_t r = ((int32_t (*)(void*, void*, void*, uint32_t))y0s_vt(self, 9))(self, a0, a1, a2);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_1_9(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    int32_t r = ((int32_t (*)(void*, void*, void*, uint32_t))y0s_vt(self, 9))(self, a0, a1, a2);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_1_10(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool a0 = (uint8_t)ARG(c, 1) != 0;
    void* a1 = (void*)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    _Bool a4 = (uint8_t)ARG(c, 5) != 0;
    void* a5 = (void*)ARG(c, 6);
    uint32_t a6 = (uint32_t)ARG(c, 7);
    void* a7 = (void*)ARG(c, 8);
    uint32_t a8 = (uint32_t)ARG(c, 9);
    int32_t r = ((int32_t (*)(void*, _Bool, void*, uint32_t, void*, _Bool, void*, uint32_t, void*, uint32_t))y0s_vt(self, 10))(self, a0, a1, a2, a3, a4, a5, a6, a7, a8);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_1_10(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool a0 = (uint8_t)ARG(c, 1) != 0;
    void* a1 = (void*)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    _Bool a4 = (uint8_t)ARG(c, 5) != 0;
    void* a5 = (void*)ARG(c, 6);
    uint32_t a6 = (uint32_t)ARG(c, 7);
    void* a7 = (void*)ARG(c, 8);
    uint32_t a8 = (uint32_t)ARG(c, 9);
    int32_t r = ((int32_t (*)(void*, _Bool, void*, uint32_t, void*, _Bool, void*, uint32_t, void*, uint32_t))y0s_vt(self, 10))(self, a0, a1, a2, a3, a4, a5, a6, a7, a8);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_1_11(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    uint32_t a3 = (uint32_t)ARG(c, 4);
    void* a4 = (void*)ARG(c, 5);
    uint32_t a5 = (uint32_t)ARG(c, 6);
    int32_t r = ((int32_t (*)(void*, void*, uint32_t, void*, uint32_t, void*, uint32_t))y0s_vt(self, 11))(self, a0, a1, a2, a3, a4, a5);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_1_11(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    uint32_t a3 = (uint32_t)ARG(c, 4);
    void* a4 = (void*)ARG(c, 5);
    uint32_t a5 = (uint32_t)ARG(c, 6);
    int32_t r = ((int32_t (*)(void*, void*, uint32_t, void*, uint32_t, void*, uint32_t))y0s_vt(self, 11))(self, a0, a1, a2, a3, a4, a5);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_1_12(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t r = ((uint32_t (*)(void*))y0s_vt(self, 12))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_1_12(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t r = ((uint32_t (*)(void*))y0s_vt(self, 12))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_1_13(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    uint32_t r = ((uint32_t (*)(void*, void*, int32_t, void*, void*))y0s_vt(self, 13))(self, a0, a1, a2, a3);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_1_13(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    uint32_t r = ((uint32_t (*)(void*, void*, int32_t, void*, void*))y0s_vt(self, 13))(self, a0, a1, a2, a3);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_1_14(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    uint32_t r = ((uint32_t (*)(void*, void*))y0s_vt(self, 14))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_1_14(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    uint32_t r = ((uint32_t (*)(void*, void*))y0s_vt(self, 14))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_1_15(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    uint64_t a2 = (uint64_t)ARG(c, 3);
    int32_t r = ((int32_t (*)(void*, void*, int32_t, uint64_t))y0s_vt(self, 15))(self, a0, a1, a2);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_1_15(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    uint64_t a2 = (uint64_t)ARG(c, 3);
    int32_t r = ((int32_t (*)(void*, void*, int32_t, uint64_t))y0s_vt(self, 15))(self, a0, a1, a2);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_1_16(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    ((void (*)(void*, uint64_t))y0s_vt(self, 16))(self, a0);
}
static void sf_1_16(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    ((void (*)(void*, uint64_t))y0s_vt(self, 16))(self, a0);
}
static void sv_1_17(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    ((void (*)(void*, uint32_t))y0s_vt(self, 17))(self, a0);
}
static void sf_1_17(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    ((void (*)(void*, uint32_t))y0s_vt(self, 17))(self, a0);
}
static void sv_1_18(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    int32_t r = ((int32_t (*)(void*, uint64_t, uint32_t))y0s_vt(self, 18))(self, a0, a1);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_1_18(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    int32_t r = ((int32_t (*)(void*, uint64_t, uint32_t))y0s_vt(self, 18))(self, a0, a1);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_1_19(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 19))(self);
    RET(c, (uint8_t)r);
}
static void sf_1_19(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 19))(self);
    RET(c, (uint8_t)r);
}
static void sv_1_20(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    uint16_t a2 = (uint16_t)ARG(c, 3);
    ((void (*)(void*, uint64_t, uint32_t, uint16_t))y0s_vt(self, 20))(self, a0, a1, a2);
}
static void sf_1_20(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    uint16_t a2 = (uint16_t)ARG(c, 3);
    ((void (*)(void*, uint64_t, uint32_t, uint16_t))y0s_vt(self, 20))(self, a0, a1, a2);
}
static void sv_1_21(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    uint64_t r = ((uint64_t (*)(void*, void*, int32_t))y0s_vt(self, 21))(self, a0, a1);
    RET(c, (uint64_t)r);
}
static void sf_1_21(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    uint64_t r = ((uint64_t (*)(void*, void*, int32_t))y0s_vt(self, 21))(self, a0, a1);
    RET(c, (uint64_t)r);
}
static void sv_1_22(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, void*, int32_t, void*))y0s_vt(self, 22))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sf_1_22(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, void*, int32_t, void*))y0s_vt(self, 22))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sv_1_23(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    _Bool a1 = (uint8_t)ARG(c, 2) != 0;
    int32_t r = ((int32_t (*)(void*, int32_t, _Bool))y0s_vt(self, 23))(self, a0, a1);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_1_23(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    _Bool a1 = (uint8_t)ARG(c, 2) != 0;
    int32_t r = ((int32_t (*)(void*, int32_t, _Bool))y0s_vt(self, 23))(self, a0, a1);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_1_24(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t r = ((int32_t (*)(void*))y0s_vt(self, 24))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_1_24(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t r = ((int32_t (*)(void*))y0s_vt(self, 24))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_1_25(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, void*))y0s_vt(self, 25))(self, a0);
    RET(c, (uint64_t)r);
}
static void sf_1_25(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, void*))y0s_vt(self, 25))(self, a0);
    RET(c, (uint64_t)r);
}
static void sv_1_26(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 26))(self);
    RET(c, (uint8_t)r);
}
static void sf_1_26(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 26))(self);
    RET(c, (uint8_t)r);
}
static void sv_1_27(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 27))(self);
    RET(c, (uint8_t)r);
}
static void sf_1_27(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 27))(self);
    RET(c, (uint8_t)r);
}
static void sv_1_28(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 28))(self);
    RET(c, (uint8_t)r);
}
static void sf_1_28(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 28))(self);
    RET(c, (uint8_t)r);
}
static void sv_1_29(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 29))(self);
    RET(c, (uint8_t)r);
}
static void sf_1_29(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 29))(self);
    RET(c, (uint8_t)r);
}
static void sv_1_30(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t r = ((uint64_t (*)(void*))y0s_vt(self, 30))(self);
    RET(c, (uint64_t)r);
}
static void sf_1_30(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t r = ((uint64_t (*)(void*))y0s_vt(self, 30))(self);
    RET(c, (uint64_t)r);
}
static void sv_1_31(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t r = ((uint64_t (*)(void*))y0s_vt(self, 31))(self);
    RET(c, (uint64_t)r);
}
static void sf_1_31(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t r = ((uint64_t (*)(void*))y0s_vt(self, 31))(self);
    RET(c, (uint64_t)r);
}
static void sv_1_32(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, int32_t))y0s_vt(self, 32))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_1_32(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, int32_t))y0s_vt(self, 32))(self, a0);
    RET(c, (uint8_t)r);
}
static const y0_hostfn vt_1[] = { sv_1_0, sv_1_1, sv_1_2, sv_1_3, sv_1_4, sv_1_5, sv_1_6, sv_1_7, sv_1_8, sv_1_9, sv_1_10, sv_1_11, sv_1_12, sv_1_13, sv_1_14, sv_1_15, sv_1_16, sv_1_17, sv_1_18, sv_1_19, sv_1_20, sv_1_21, sv_1_22, sv_1_23, sv_1_24, sv_1_25, sv_1_26, sv_1_27, sv_1_28, sv_1_29, sv_1_30, sv_1_31, sv_1_32 };
static void sv_2_0(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* r = ((void* (*)(void*))y0s_vt(self, 0))(self);
    RET(c, (uint64_t)r);
}
static void sf_2_0(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* r = ((void* (*)(void*))y0s_vt(self, 0))(self);
    RET(c, (uint64_t)r);
}
static void sv_2_1(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, void*))y0s_vt(self, 1))(self, a0);
    RET(c, (uint64_t)r);
}
static void sf_2_1(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, void*))y0s_vt(self, 1))(self, a0);
    RET(c, (uint64_t)r);
}
static void sv_2_2(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t r = ((int32_t (*)(void*))y0s_vt(self, 2))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_2_2(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t r = ((int32_t (*)(void*))y0s_vt(self, 2))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_2_3(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, int32_t))y0s_vt(self, 3))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_2_3(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, int32_t))y0s_vt(self, 3))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_2_4(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t ret = ARG(c, 1);
    int32_t a0 = (int32_t)ARG(c, 2);
    int32_t a1 = (int32_t)ARG(c, 3);
    uint64_t r = ((uint64_t (*)(void*, int32_t, int32_t))y0s_vt(self, 4))(self, a0, a1);
    memcpy((void*)ret, &r, 8);
    RET(c, ret);
}
static void sf_2_4(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    uint64_t r = ((uint64_t (*)(void*, int32_t, int32_t))y0s_vt(self, 4))(self, a0, a1);
    RET(c, r);
}
static void sv_2_5(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, uint64_t))y0s_vt(self, 5))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_2_5(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, uint64_t))y0s_vt(self, 5))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_2_6(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, uint64_t))y0s_vt(self, 6))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_2_6(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, uint64_t))y0s_vt(self, 6))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_2_7(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* r = ((void* (*)(void*, uint64_t))y0s_vt(self, 7))(self, a0);
    RET(c, (uint64_t)r);
}
static void sf_2_7(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* r = ((void* (*)(void*, uint64_t))y0s_vt(self, 7))(self, a0);
    RET(c, (uint64_t)r);
}
static void sv_2_8(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*))y0s_vt(self, 8))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_2_8(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*))y0s_vt(self, 8))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_2_9(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* r = ((void* (*)(void*, uint64_t, int32_t))y0s_vt(self, 9))(self, a0, a1);
    RET(c, (uint64_t)r);
}
static void sf_2_9(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* r = ((void* (*)(void*, uint64_t, int32_t))y0s_vt(self, 9))(self, a0, a1);
    RET(c, (uint64_t)r);
}
static void sv_2_10(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, uint64_t))y0s_vt(self, 10))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_2_10(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, uint64_t))y0s_vt(self, 10))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_2_11(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* r = ((void* (*)(void*, uint64_t))y0s_vt(self, 11))(self, a0);
    RET(c, (uint64_t)r);
}
static void sf_2_11(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* r = ((void* (*)(void*, uint64_t))y0s_vt(self, 11))(self, a0);
    RET(c, (uint64_t)r);
}
static void sv_2_12(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t r = ((int32_t (*)(void*))y0s_vt(self, 12))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_2_12(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t r = ((int32_t (*)(void*))y0s_vt(self, 12))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_2_13(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int16_t r = ((int16_t (*)(void*, int32_t))y0s_vt(self, 13))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_2_13(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int16_t r = ((int16_t (*)(void*, int32_t))y0s_vt(self, 13))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_2_14(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int16_t a0 = (int16_t)ARG(c, 1);
    void* r = ((void* (*)(void*, int16_t))y0s_vt(self, 14))(self, a0);
    RET(c, (uint64_t)r);
}
static void sf_2_14(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int16_t a0 = (int16_t)ARG(c, 1);
    void* r = ((void* (*)(void*, int16_t))y0s_vt(self, 14))(self, a0);
    RET(c, (uint64_t)r);
}
static void sv_2_15(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int16_t a0 = (int16_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, int16_t))y0s_vt(self, 15))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_2_15(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int16_t a0 = (int16_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, int16_t))y0s_vt(self, 15))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_2_16(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int16_t a0 = (int16_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    ((void (*)(void*, int16_t, void*, int32_t))y0s_vt(self, 16))(self, a0, a1, a2);
}
static void sf_2_16(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int16_t a0 = (int16_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    ((void (*)(void*, int16_t, void*, int32_t))y0s_vt(self, 16))(self, a0, a1, a2);
}
static void sv_2_17(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, int32_t))y0s_vt(self, 17))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_2_17(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, int32_t))y0s_vt(self, 17))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_2_18(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t r = ((int32_t (*)(void*))y0s_vt(self, 18))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_2_18(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t r = ((int32_t (*)(void*))y0s_vt(self, 18))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_2_19(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t ret = ARG(c, 1);
    int32_t a0 = (int32_t)ARG(c, 2);
    uint64_t r = ((uint64_t (*)(void*, int32_t))y0s_vt(self, 19))(self, a0);
    memcpy((void*)ret, &r, 8);
    RET(c, ret);
}
static void sf_2_19(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, int32_t))y0s_vt(self, 19))(self, a0);
    RET(c, r);
}
static void sv_2_20(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* r = ((void* (*)(void*, uint64_t))y0s_vt(self, 20))(self, a0);
    RET(c, (uint64_t)r);
}
static void sf_2_20(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* r = ((void* (*)(void*, uint64_t))y0s_vt(self, 20))(self, a0);
    RET(c, (uint64_t)r);
}
static void sv_2_21(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* r = ((void* (*)(void*, uint64_t))y0s_vt(self, 21))(self, a0);
    RET(c, (uint64_t)r);
}
static void sf_2_21(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* r = ((void* (*)(void*, uint64_t))y0s_vt(self, 21))(self, a0);
    RET(c, (uint64_t)r);
}
static void sv_2_22(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*, void*, void*))y0s_vt(self, 22))(self, a0, a1, a2, a3);
    RET(c, (uint8_t)r);
}
static void sf_2_22(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*, void*, void*))y0s_vt(self, 22))(self, a0, a1, a2, a3);
    RET(c, (uint8_t)r);
}
static void sv_2_23(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    uint64_t r = ((uint64_t (*)(void*, void*, int32_t))y0s_vt(self, 23))(self, a0, a1);
    RET(c, (uint64_t)r);
}
static void sf_2_23(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    uint64_t r = ((uint64_t (*)(void*, void*, int32_t))y0s_vt(self, 23))(self, a0, a1);
    RET(c, (uint64_t)r);
}
static void sv_2_24(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, uint64_t))y0s_vt(self, 24))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_2_24(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, uint64_t))y0s_vt(self, 24))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_2_25(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t ret = ARG(c, 1);
    uint64_t a0 = (uint64_t)ARG(c, 2);
    int32_t a1 = (int32_t)ARG(c, 3);
    uint64_t r = ((uint64_t (*)(void*, uint64_t, int32_t))y0s_vt(self, 25))(self, a0, a1);
    memcpy((void*)ret, &r, 8);
    RET(c, ret);
}
static void sf_2_25(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    uint64_t r = ((uint64_t (*)(void*, uint64_t, int32_t))y0s_vt(self, 25))(self, a0, a1);
    RET(c, r);
}
static void sv_2_26(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, uint64_t))y0s_vt(self, 26))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_2_26(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, uint64_t))y0s_vt(self, 26))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_2_27(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    _Bool a1 = (uint8_t)ARG(c, 2) != 0;
    ((void (*)(void*, uint64_t, _Bool))y0s_vt(self, 27))(self, a0, a1);
}
static void sf_2_27(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    _Bool a1 = (uint8_t)ARG(c, 2) != 0;
    ((void (*)(void*, uint64_t, _Bool))y0s_vt(self, 27))(self, a0, a1);
}
static void sv_2_28(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    ((void (*)(void*, void*))y0s_vt(self, 28))(self, a0);
}
static void sf_2_28(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    ((void (*)(void*, void*))y0s_vt(self, 28))(self, a0);
}
static void sv_2_29(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    ((void (*)(void*, void*, uint64_t))y0s_vt(self, 29))(self, a0, a1);
}
static void sf_2_29(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    ((void (*)(void*, void*, uint64_t))y0s_vt(self, 29))(self, a0, a1);
}
static void sv_2_30(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    ((void (*)(void*, void*, int32_t))y0s_vt(self, 30))(self, a0, a1);
}
static void sf_2_30(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    ((void (*)(void*, void*, int32_t))y0s_vt(self, 30))(self, a0, a1);
}
static void sv_2_31(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    ((void (*)(void*, uint32_t, int32_t))y0s_vt(self, 31))(self, a0, a1);
}
static void sf_2_31(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    ((void (*)(void*, uint32_t, int32_t))y0s_vt(self, 31))(self, a0, a1);
}
static void sv_2_32(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    ((void (*)(void*, uint64_t))y0s_vt(self, 32))(self, a0);
}
static void sf_2_32(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    ((void (*)(void*, uint64_t))y0s_vt(self, 32))(self, a0);
}
static void sv_2_33(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    ((void (*)(void*, uint64_t))y0s_vt(self, 33))(self, a0);
}
static void sf_2_33(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    ((void (*)(void*, uint64_t))y0s_vt(self, 33))(self, a0);
}
static void sv_2_34(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, uint64_t))y0s_vt(self, 34))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_2_34(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, uint64_t))y0s_vt(self, 34))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_2_35(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, uint64_t))y0s_vt(self, 35))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_2_35(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, uint64_t))y0s_vt(self, 35))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_2_36(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, uint64_t))y0s_vt(self, 36))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_2_36(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, uint64_t))y0s_vt(self, 36))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_2_37(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    _Bool a1 = (uint8_t)ARG(c, 2) != 0;
    _Bool r = ((_Bool (*)(void*, uint64_t, _Bool))y0s_vt(self, 37))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_2_37(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    _Bool a1 = (uint8_t)ARG(c, 2) != 0;
    _Bool r = ((_Bool (*)(void*, uint64_t, _Bool))y0s_vt(self, 37))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_2_38(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, uint64_t))y0s_vt(self, 38))(self, a0);
    RET(c, (uint64_t)r);
}
static void sf_2_38(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, uint64_t))y0s_vt(self, 38))(self, a0);
    RET(c, (uint64_t)r);
}
static void sv_2_39(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t ret = ARG(c, 1);
    uint64_t a0 = (uint64_t)ARG(c, 2);
    uint64_t r = ((uint64_t (*)(void*, uint64_t))y0s_vt(self, 39))(self, a0);
    memcpy((void*)ret, &r, 8);
    RET(c, ret);
}
static void sf_2_39(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, uint64_t))y0s_vt(self, 39))(self, a0);
    RET(c, r);
}
static void sv_2_40(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, uint64_t))y0s_vt(self, 40))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_2_40(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, uint64_t))y0s_vt(self, 40))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_2_41(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t ret = ARG(c, 1);
    uint64_t a0 = (uint64_t)ARG(c, 2);
    int32_t a1 = (int32_t)ARG(c, 3);
    uint64_t r = ((uint64_t (*)(void*, uint64_t, int32_t))y0s_vt(self, 41))(self, a0, a1);
    memcpy((void*)ret, &r, 8);
    RET(c, ret);
}
static void sf_2_41(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    uint64_t r = ((uint64_t (*)(void*, uint64_t, int32_t))y0s_vt(self, 41))(self, a0, a1);
    RET(c, r);
}
static void sv_2_42(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t r = ((uint32_t (*)(void*))y0s_vt(self, 42))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_2_42(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t r = ((uint32_t (*)(void*))y0s_vt(self, 42))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_2_43(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, void*, void*))y0s_vt(self, 43))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_2_43(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, void*, void*))y0s_vt(self, 43))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_2_44(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    ((void (*)(void*))y0s_vt(self, 44))(self);
}
static void sf_2_44(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    ((void (*)(void*))y0s_vt(self, 44))(self);
}
static void sv_2_45(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* r = ((void* (*)(void*, uint64_t, void*))y0s_vt(self, 45))(self, a0, a1);
    RET(c, (uint64_t)r);
}
static void sf_2_45(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* r = ((void* (*)(void*, uint64_t, void*))y0s_vt(self, 45))(self, a0, a1);
    RET(c, (uint64_t)r);
}
static void sv_2_46(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, uint64_t))y0s_vt(self, 46))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_2_46(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, uint64_t))y0s_vt(self, 46))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_2_47(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* r = ((void* (*)(void*, uint64_t, int32_t))y0s_vt(self, 47))(self, a0, a1);
    RET(c, (uint64_t)r);
}
static void sf_2_47(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* r = ((void* (*)(void*, uint64_t, int32_t))y0s_vt(self, 47))(self, a0, a1);
    RET(c, (uint64_t)r);
}
static void sv_2_48(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    ((void (*)(void*, uint64_t))y0s_vt(self, 48))(self, a0);
}
static void sf_2_48(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    ((void (*)(void*, uint64_t))y0s_vt(self, 48))(self, a0);
}
static void sv_2_49(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*))y0s_vt(self, 49))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_2_49(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*))y0s_vt(self, 49))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_2_50(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t r = ((int32_t (*)(void*))y0s_vt(self, 50))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_2_50(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t r = ((int32_t (*)(void*))y0s_vt(self, 50))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_2_51(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t ret = ARG(c, 1);
    int32_t a0 = (int32_t)ARG(c, 2);
    uint64_t r = ((uint64_t (*)(void*, int32_t))y0s_vt(self, 51))(self, a0);
    memcpy((void*)ret, &r, 8);
    RET(c, ret);
}
static void sf_2_51(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, int32_t))y0s_vt(self, 51))(self, a0);
    RET(c, r);
}
static void sv_2_52(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, uint64_t))y0s_vt(self, 52))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_2_52(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, uint64_t))y0s_vt(self, 52))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_2_53(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint32_t r = ((uint32_t (*)(void*, uint64_t))y0s_vt(self, 53))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_2_53(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint32_t r = ((uint32_t (*)(void*, uint64_t))y0s_vt(self, 53))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_2_54(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, uint64_t))y0s_vt(self, 54))(self, a0);
    RET(c, (uint64_t)r);
}
static void sf_2_54(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, uint64_t))y0s_vt(self, 54))(self, a0);
    RET(c, (uint64_t)r);
}
static void sv_2_55(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, uint64_t))y0s_vt(self, 55))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_2_55(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, uint64_t))y0s_vt(self, 55))(self, a0);
    RET(c, (uint8_t)r);
}
static void sv_2_56(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, uint64_t))y0s_vt(self, 56))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_2_56(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, uint64_t))y0s_vt(self, 56))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_2_57(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t ret = ARG(c, 1);
    uint64_t a0 = (uint64_t)ARG(c, 2);
    int32_t a1 = (int32_t)ARG(c, 3);
    uint64_t r = ((uint64_t (*)(void*, uint64_t, int32_t))y0s_vt(self, 57))(self, a0, a1);
    memcpy((void*)ret, &r, 8);
    RET(c, ret);
}
static void sf_2_57(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    uint64_t r = ((uint64_t (*)(void*, uint64_t, int32_t))y0s_vt(self, 57))(self, a0, a1);
    RET(c, r);
}
static void sv_2_58(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*))y0s_vt(self, 58))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_2_58(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*))y0s_vt(self, 58))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_2_59(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    int32_t a3 = (int32_t)ARG(c, 4);
    void* a4 = (void*)ARG(c, 5);
    void* a5 = (void*)ARG(c, 6);
    int32_t r = ((int32_t (*)(void*, uint64_t, int32_t, void*, int32_t, void*, void*))y0s_vt(self, 59))(self, a0, a1, a2, a3, a4, a5);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_2_59(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    int32_t a3 = (int32_t)ARG(c, 4);
    void* a4 = (void*)ARG(c, 5);
    void* a5 = (void*)ARG(c, 6);
    int32_t r = ((int32_t (*)(void*, uint64_t, int32_t, void*, int32_t, void*, void*))y0s_vt(self, 59))(self, a0, a1, a2, a3, a4, a5);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_2_60(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, uint64_t))y0s_vt(self, 60))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_2_60(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, uint64_t))y0s_vt(self, 60))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_2_61(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, uint64_t))y0s_vt(self, 61))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_2_61(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, uint64_t))y0s_vt(self, 61))(self, a0);
    RET(c, (uint8_t)r);
}
static void sv_2_62(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, uint64_t))y0s_vt(self, 62))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_2_62(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, uint64_t))y0s_vt(self, 62))(self, a0);
    RET(c, (uint8_t)r);
}
static void sv_2_63(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, uint64_t))y0s_vt(self, 63))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_2_63(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, uint64_t))y0s_vt(self, 63))(self, a0);
    RET(c, (uint8_t)r);
}
static void sv_2_64(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool a0 = (uint8_t)ARG(c, 1) != 0;
    _Bool r = ((_Bool (*)(void*, _Bool))y0s_vt(self, 64))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_2_64(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool a0 = (uint8_t)ARG(c, 1) != 0;
    _Bool r = ((_Bool (*)(void*, _Bool))y0s_vt(self, 64))(self, a0);
    RET(c, (uint8_t)r);
}
static void sv_2_65(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*))y0s_vt(self, 65))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_2_65(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*))y0s_vt(self, 65))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_2_66(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    int32_t a3 = (int32_t)ARG(c, 4);
    void* a4 = (void*)ARG(c, 5);
    int32_t r = ((int32_t (*)(void*, uint64_t, int32_t, void*, int32_t, void*))y0s_vt(self, 66))(self, a0, a1, a2, a3, a4);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_2_66(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    int32_t a3 = (int32_t)ARG(c, 4);
    void* a4 = (void*)ARG(c, 5);
    int32_t r = ((int32_t (*)(void*, uint64_t, int32_t, void*, int32_t, void*))y0s_vt(self, 66))(self, a0, a1, a2, a3, a4);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_2_67(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, uint64_t))y0s_vt(self, 67))(self, a0);
    RET(c, (uint64_t)r);
}
static void sf_2_67(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, uint64_t))y0s_vt(self, 67))(self, a0);
    RET(c, (uint64_t)r);
}
static void sv_2_68(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, uint64_t))y0s_vt(self, 68))(self, a0);
    RET(c, (uint64_t)r);
}
static void sf_2_68(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, uint64_t))y0s_vt(self, 68))(self, a0);
    RET(c, (uint64_t)r);
}
static void sv_2_69(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, uint32_t))y0s_vt(self, 69))(self, a0);
    RET(c, (uint64_t)r);
}
static void sf_2_69(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, uint32_t))y0s_vt(self, 69))(self, a0);
    RET(c, (uint64_t)r);
}
static void sv_2_70(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, uint64_t))y0s_vt(self, 70))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_2_70(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, uint64_t))y0s_vt(self, 70))(self, a0);
    RET(c, (uint8_t)r);
}
static void sv_2_71(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, uint64_t))y0s_vt(self, 71))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_2_71(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, uint64_t))y0s_vt(self, 71))(self, a0);
    RET(c, (uint8_t)r);
}
static void sv_2_72(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t r = ((int32_t (*)(void*))y0s_vt(self, 72))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_2_72(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t r = ((int32_t (*)(void*))y0s_vt(self, 72))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_2_73(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    ((void (*)(void*, uint64_t))y0s_vt(self, 73))(self, a0);
}
static void sf_2_73(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    ((void (*)(void*, uint64_t))y0s_vt(self, 73))(self, a0);
}
static void sv_2_74(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, void*))y0s_vt(self, 74))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_2_74(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, void*))y0s_vt(self, 74))(self, a0);
    RET(c, (uint8_t)r);
}
static void sv_2_75(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    ((void (*)(void*, void*))y0s_vt(self, 75))(self, a0);
}
static void sf_2_75(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    ((void (*)(void*, void*))y0s_vt(self, 75))(self, a0);
}
static void sv_2_76(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, uint64_t))y0s_vt(self, 76))(self, a0);
    RET(c, (uint64_t)r);
}
static void sf_2_76(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, uint64_t))y0s_vt(self, 76))(self, a0);
    RET(c, (uint64_t)r);
}
static void sv_2_77(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, int32_t))y0s_vt(self, 77))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_2_77(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, int32_t))y0s_vt(self, 77))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_2_78(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    void* r = ((void* (*)(void*, uint64_t, int32_t, int32_t))y0s_vt(self, 78))(self, a0, a1, a2);
    RET(c, (uint64_t)r);
}
static void sf_2_78(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    void* r = ((void* (*)(void*, uint64_t, int32_t, int32_t))y0s_vt(self, 78))(self, a0, a1, a2);
    RET(c, (uint64_t)r);
}
static void sv_2_79(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    uint32_t r = ((uint32_t (*)(void*, uint64_t, int32_t, int32_t))y0s_vt(self, 79))(self, a0, a1, a2);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_2_79(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    uint32_t r = ((uint32_t (*)(void*, uint64_t, int32_t, int32_t))y0s_vt(self, 79))(self, a0, a1, a2);
    RET(c, (uint64_t)(uint32_t)r);
}
static const y0_hostfn vt_2[] = { sv_2_0, sv_2_1, sv_2_2, sv_2_3, sv_2_4, sv_2_5, sv_2_6, sv_2_7, sv_2_8, sv_2_9, sv_2_10, sv_2_11, sv_2_12, sv_2_13, sv_2_14, sv_2_15, sv_2_16, sv_2_17, sv_2_18, sv_2_19, sv_2_20, sv_2_21, sv_2_22, sv_2_23, sv_2_24, sv_2_25, sv_2_26, sv_2_27, sv_2_28, sv_2_29, sv_2_30, sv_2_31, sv_2_32, sv_2_33, sv_2_34, sv_2_35, sv_2_36, sv_2_37, sv_2_38, sv_2_39, sv_2_40, sv_2_41, sv_2_42, sv_2_43, sv_2_44, sv_2_45, sv_2_46, sv_2_47, sv_2_48, sv_2_49, sv_2_50, sv_2_51, sv_2_52, sv_2_53, sv_2_54, sv_2_55, sv_2_56, sv_2_57, sv_2_58, sv_2_59, sv_2_60, sv_2_61, sv_2_62, sv_2_63, sv_2_64, sv_2_65, sv_2_66, sv_2_67, sv_2_68, sv_2_69, sv_2_70, sv_2_71, sv_2_72, sv_2_73, sv_2_74, sv_2_75, sv_2_76, sv_2_77, sv_2_78, sv_2_79 };
static void sv_3_0(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t r = ((uint32_t (*)(void*))y0s_vt(self, 0))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_3_0(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t r = ((uint32_t (*)(void*))y0s_vt(self, 0))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_3_1(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t r = ((uint32_t (*)(void*))y0s_vt(self, 1))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_3_1(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t r = ((uint32_t (*)(void*))y0s_vt(self, 1))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_3_2(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t r = ((int32_t (*)(void*))y0s_vt(self, 2))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_3_2(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t r = ((int32_t (*)(void*))y0s_vt(self, 2))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_3_3(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t r = ((uint32_t (*)(void*))y0s_vt(self, 3))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_3_3(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t r = ((uint32_t (*)(void*))y0s_vt(self, 3))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_3_4(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* r = ((void* (*)(void*))y0s_vt(self, 4))(self);
    RET(c, (uint64_t)r);
}
static void sf_3_4(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* r = ((void* (*)(void*))y0s_vt(self, 4))(self);
    RET(c, (uint64_t)r);
}
static void sv_3_5(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, int32_t, void*, void*))y0s_vt(self, 5))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sf_3_5(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, int32_t, void*, void*))y0s_vt(self, 5))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sv_3_6(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, int32_t, void*, int32_t))y0s_vt(self, 6))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sf_3_6(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, int32_t, void*, int32_t))y0s_vt(self, 6))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sv_3_7(y0_ctx* c) {
    y0s_warn("private method bool ISteamUtils::GetCSERIPPort(uint32 *, uint16 *) is not bridged, returning 0");
    RET(c, 0);
}
static void sv_3_8(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint8_t r = ((uint8_t (*)(void*))y0s_vt(self, 8))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_3_8(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint8_t r = ((uint8_t (*)(void*))y0s_vt(self, 8))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_3_9(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t r = ((uint32_t (*)(void*))y0s_vt(self, 9))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_3_9(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t r = ((uint32_t (*)(void*))y0s_vt(self, 9))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_3_10(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    ((void (*)(void*, int32_t))y0s_vt(self, 10))(self, a0);
}
static void sf_3_10(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    ((void (*)(void*, int32_t))y0s_vt(self, 10))(self, a0);
}
static void sv_3_11(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*))y0s_vt(self, 11))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_3_11(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*))y0s_vt(self, 11))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_3_12(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, uint64_t))y0s_vt(self, 12))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_3_12(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, uint64_t))y0s_vt(self, 12))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_3_13(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    int32_t a3 = (int32_t)ARG(c, 4);
    void* a4 = (void*)ARG(c, 5);
    _Bool r = y0s_api_call_result(self, 13, a0, (uint64_t)a1, a2, a3, a4);
    RET(c, r);
}
static void sf_3_13(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    int32_t a3 = (int32_t)ARG(c, 4);
    void* a4 = (void*)ARG(c, 5);
    _Bool r = y0s_api_call_result(self, 13, a0, (uint64_t)a1, a2, a3, a4);
    RET(c, r);
}
static void sv_3_14(y0_ctx* c) {
    void* self = y0s_self(c->rcx);
    RET(c, ((uint64_t (*)(void*))y0s_vt(self, 14))(self));
}
static void sv_3_15(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t r = ((uint32_t (*)(void*))y0s_vt(self, 15))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_3_15(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t r = ((uint32_t (*)(void*))y0s_vt(self, 15))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_3_16(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = y0s_fnptr("SteamAPIWarningMessageHook_t", "ISteamUtils::SetWarningMessageHook", ARG(c, 1));
    ((void (*)(void*, void*))y0s_vt(self, 16))(self, a0);
}
static void sf_3_16(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = y0s_fnptr("SteamAPIWarningMessageHook_t", "ISteamUtils::SetWarningMessageHook", ARG(c, 1));
    ((void (*)(void*, void*))y0s_vt(self, 16))(self, a0);
}
static void sv_3_17(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 17))(self);
    RET(c, (uint8_t)r);
}
static void sf_3_17(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 17))(self);
    RET(c, (uint8_t)r);
}
static void sv_3_18(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 18))(self);
    RET(c, (uint8_t)r);
}
static void sf_3_18(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 18))(self);
    RET(c, (uint8_t)r);
}
static void sv_3_19(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, void*))y0s_vt(self, 19))(self, a0);
    RET(c, (uint64_t)r);
}
static void sf_3_19(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, void*))y0s_vt(self, 19))(self, a0);
    RET(c, (uint64_t)r);
}
static void sv_3_20(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    uint32_t a3 = (uint32_t)ARG(c, 4);
    void* a4 = (void*)ARG(c, 5);
    _Bool r = ((_Bool (*)(void*, int32_t, int32_t, void*, uint32_t, void*))y0s_vt(self, 20))(self, a0, a1, a2, a3, a4);
    RET(c, (uint8_t)r);
}
static void sf_3_20(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    uint32_t a3 = (uint32_t)ARG(c, 4);
    void* a4 = (void*)ARG(c, 5);
    _Bool r = ((_Bool (*)(void*, int32_t, int32_t, void*, uint32_t, void*))y0s_vt(self, 20))(self, a0, a1, a2, a3, a4);
    RET(c, (uint8_t)r);
}
static void sv_3_21(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t r = ((uint32_t (*)(void*))y0s_vt(self, 21))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_3_21(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t r = ((uint32_t (*)(void*))y0s_vt(self, 21))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_3_22(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, void*, uint32_t))y0s_vt(self, 22))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_3_22(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, void*, uint32_t))y0s_vt(self, 22))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_3_23(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* r = ((void* (*)(void*))y0s_vt(self, 23))(self);
    RET(c, (uint64_t)r);
}
static void sf_3_23(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* r = ((void* (*)(void*))y0s_vt(self, 23))(self);
    RET(c, (uint64_t)r);
}
static void sv_3_24(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 24))(self);
    RET(c, (uint8_t)r);
}
static void sf_3_24(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 24))(self);
    RET(c, (uint8_t)r);
}
static void sv_3_25(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    ((void (*)(void*, int32_t, int32_t))y0s_vt(self, 25))(self, a0, a1);
}
static void sf_3_25(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    ((void (*)(void*, int32_t, int32_t))y0s_vt(self, 25))(self, a0, a1);
}
static void sv_3_26(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 26))(self);
    RET(c, (uint8_t)r);
}
static void sf_3_26(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 26))(self);
    RET(c, (uint8_t)r);
}
static void sv_3_27(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    ((void (*)(void*))y0s_vt(self, 27))(self);
}
static void sf_3_27(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    ((void (*)(void*))y0s_vt(self, 27))(self);
}
static void sv_3_28(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 28))(self);
    RET(c, (uint8_t)r);
}
static void sf_3_28(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 28))(self);
    RET(c, (uint8_t)r);
}
static void sv_3_29(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool a0 = (uint8_t)ARG(c, 1) != 0;
    ((void (*)(void*, _Bool))y0s_vt(self, 29))(self, a0);
}
static void sf_3_29(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool a0 = (uint8_t)ARG(c, 1) != 0;
    ((void (*)(void*, _Bool))y0s_vt(self, 29))(self, a0);
}
static void sv_3_30(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 30))(self);
    RET(c, (uint8_t)r);
}
static void sf_3_30(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 30))(self);
    RET(c, (uint8_t)r);
}
static void sv_3_31(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, uint32_t))y0s_vt(self, 31))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_3_31(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, uint32_t))y0s_vt(self, 31))(self, a0);
    RET(c, (uint8_t)r);
}
static void sv_3_32(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    uint32_t a4 = (uint32_t)ARG(c, 5);
    int32_t r = ((int32_t (*)(void*, int32_t, uint64_t, void*, void*, uint32_t))y0s_vt(self, 32))(self, a0, a1, a2, a3, a4);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_3_32(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    uint32_t a4 = (uint32_t)ARG(c, 5);
    int32_t r = ((int32_t (*)(void*, int32_t, uint64_t, void*, void*, uint32_t))y0s_vt(self, 32))(self, a0, a1, a2, a3, a4);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_3_33(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, int32_t))y0s_vt(self, 33))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_3_33(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, int32_t))y0s_vt(self, 33))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_3_34(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 34))(self);
    RET(c, (uint8_t)r);
}
static void sf_3_34(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 34))(self);
    RET(c, (uint8_t)r);
}
static void sv_3_35(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    int32_t a3 = (int32_t)ARG(c, 4);
    int32_t a4 = (int32_t)ARG(c, 5);
    _Bool r = ((_Bool (*)(void*, int32_t, int32_t, int32_t, int32_t, int32_t))y0s_vt(self, 35))(self, a0, a1, a2, a3, a4);
    RET(c, (uint8_t)r);
}
static void sf_3_35(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    int32_t a3 = (int32_t)ARG(c, 4);
    int32_t a4 = (int32_t)ARG(c, 5);
    _Bool r = ((_Bool (*)(void*, int32_t, int32_t, int32_t, int32_t, int32_t))y0s_vt(self, 35))(self, a0, a1, a2, a3, a4);
    RET(c, (uint8_t)r);
}
static void sv_3_36(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool a0 = (uint8_t)ARG(c, 1) != 0;
    ((void (*)(void*, _Bool))y0s_vt(self, 36))(self, a0);
}
static void sf_3_36(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool a0 = (uint8_t)ARG(c, 1) != 0;
    ((void (*)(void*, _Bool))y0s_vt(self, 36))(self, a0);
}
static void sv_3_37(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 37))(self);
    RET(c, (uint8_t)r);
}
static void sf_3_37(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 37))(self);
    RET(c, (uint8_t)r);
}
static const y0_hostfn vt_3[] = { sv_3_0, sv_3_1, sv_3_2, sv_3_3, sv_3_4, sv_3_5, sv_3_6, sv_3_7, sv_3_8, sv_3_9, sv_3_10, sv_3_11, sv_3_12, sv_3_13, sv_3_14, sv_3_15, sv_3_16, sv_3_17, sv_3_18, sv_3_19, sv_3_20, sv_3_21, sv_3_22, sv_3_23, sv_3_24, sv_3_25, sv_3_26, sv_3_27, sv_3_28, sv_3_29, sv_3_30, sv_3_31, sv_3_32, sv_3_33, sv_3_34, sv_3_35, sv_3_36, sv_3_37 };
static void sv_4_0(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t r = ((int32_t (*)(void*))y0s_vt(self, 0))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_4_0(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t r = ((int32_t (*)(void*))y0s_vt(self, 0))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_4_1(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    void* a4 = (void*)ARG(c, 5);
    void* a5 = (void*)ARG(c, 6);
    void* a6 = (void*)ARG(c, 7);
    _Bool r = ((_Bool (*)(void*, int32_t, void*, void*, void*, void*, void*, void*))y0s_vt(self, 1))(self, a0, a1, a2, a3, a4, a5, a6);
    RET(c, (uint8_t)r);
}
static void sf_4_1(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    void* a4 = (void*)ARG(c, 5);
    void* a5 = (void*)ARG(c, 6);
    void* a6 = (void*)ARG(c, 7);
    _Bool r = ((_Bool (*)(void*, int32_t, void*, void*, void*, void*, void*, void*))y0s_vt(self, 1))(self, a0, a1, a2, a3, a4, a5, a6);
    RET(c, (uint8_t)r);
}
static void sv_4_2(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    uint16_t a2 = (uint16_t)ARG(c, 3);
    uint16_t a3 = (uint16_t)ARG(c, 4);
    uint32_t a4 = (uint32_t)ARG(c, 5);
    uint32_t a5 = (uint32_t)ARG(c, 6);
    int32_t r = ((int32_t (*)(void*, uint32_t, uint32_t, uint16_t, uint16_t, uint32_t, uint32_t))y0s_vt(self, 2))(self, a0, a1, a2, a3, a4, a5);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_4_2(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    uint16_t a2 = (uint16_t)ARG(c, 3);
    uint16_t a3 = (uint16_t)ARG(c, 4);
    uint32_t a4 = (uint32_t)ARG(c, 5);
    uint32_t a5 = (uint32_t)ARG(c, 6);
    int32_t r = ((int32_t (*)(void*, uint32_t, uint32_t, uint16_t, uint16_t, uint32_t, uint32_t))y0s_vt(self, 2))(self, a0, a1, a2, a3, a4, a5);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_4_3(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    uint16_t a2 = (uint16_t)ARG(c, 3);
    uint16_t a3 = (uint16_t)ARG(c, 4);
    uint32_t a4 = (uint32_t)ARG(c, 5);
    _Bool r = ((_Bool (*)(void*, uint32_t, uint32_t, uint16_t, uint16_t, uint32_t))y0s_vt(self, 3))(self, a0, a1, a2, a3, a4);
    RET(c, (uint8_t)r);
}
static void sf_4_3(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    uint16_t a2 = (uint16_t)ARG(c, 3);
    uint16_t a3 = (uint16_t)ARG(c, 4);
    uint32_t a4 = (uint32_t)ARG(c, 5);
    _Bool r = ((_Bool (*)(void*, uint32_t, uint32_t, uint16_t, uint16_t, uint32_t))y0s_vt(self, 3))(self, a0, a1, a2, a3, a4);
    RET(c, (uint8_t)r);
}
static void sv_4_4(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t r = ((uint64_t (*)(void*))y0s_vt(self, 4))(self);
    RET(c, (uint64_t)r);
}
static void sf_4_4(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t r = ((uint64_t (*)(void*))y0s_vt(self, 4))(self);
    RET(c, (uint64_t)r);
}
static void sv_4_5(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    ((void (*)(void*, void*, void*, int32_t))y0s_vt(self, 5))(self, a0, a1, a2);
}
static void sf_4_5(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    ((void (*)(void*, void*, void*, int32_t))y0s_vt(self, 5))(self, a0, a1, a2);
}
static void sv_4_6(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    ((void (*)(void*, void*, int32_t, int32_t))y0s_vt(self, 6))(self, a0, a1, a2);
}
static void sf_4_6(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    ((void (*)(void*, void*, int32_t, int32_t))y0s_vt(self, 6))(self, a0, a1, a2);
}
static void sv_4_7(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    ((void (*)(void*, void*, int32_t))y0s_vt(self, 7))(self, a0, a1);
}
static void sf_4_7(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    ((void (*)(void*, void*, int32_t))y0s_vt(self, 7))(self, a0, a1);
}
static void sv_4_8(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    ((void (*)(void*, int32_t))y0s_vt(self, 8))(self, a0);
}
static void sf_4_8(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    ((void (*)(void*, int32_t))y0s_vt(self, 8))(self, a0);
}
static void sv_4_9(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    ((void (*)(void*, int32_t))y0s_vt(self, 9))(self, a0);
}
static void sf_4_9(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    ((void (*)(void*, int32_t))y0s_vt(self, 9))(self, a0);
}
static void sv_4_10(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    ((void (*)(void*, int32_t))y0s_vt(self, 10))(self, a0);
}
static void sf_4_10(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    ((void (*)(void*, int32_t))y0s_vt(self, 10))(self, a0);
}
static void sv_4_11(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    ((void (*)(void*, uint64_t))y0s_vt(self, 11))(self, a0);
}
static void sf_4_11(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    ((void (*)(void*, uint64_t))y0s_vt(self, 11))(self, a0);
}
static void sv_4_12(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t ret = ARG(c, 1);
    int32_t a0 = (int32_t)ARG(c, 2);
    uint64_t r = ((uint64_t (*)(void*, int32_t))y0s_vt(self, 12))(self, a0);
    memcpy((void*)ret, &r, 8);
    RET(c, ret);
}
static void sf_4_12(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, int32_t))y0s_vt(self, 12))(self, a0);
    RET(c, r);
}
static void sv_4_13(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    uint64_t r = ((uint64_t (*)(void*, int32_t, int32_t))y0s_vt(self, 13))(self, a0, a1);
    RET(c, (uint64_t)r);
}
static void sf_4_13(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    uint64_t r = ((uint64_t (*)(void*, int32_t, int32_t))y0s_vt(self, 13))(self, a0, a1);
    RET(c, (uint64_t)r);
}
static void sv_4_14(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, uint64_t))y0s_vt(self, 14))(self, a0);
    RET(c, (uint64_t)r);
}
static void sf_4_14(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, uint64_t))y0s_vt(self, 14))(self, a0);
    RET(c, (uint64_t)r);
}
static void sv_4_15(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    ((void (*)(void*, uint64_t))y0s_vt(self, 15))(self, a0);
}
static void sf_4_15(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    ((void (*)(void*, uint64_t))y0s_vt(self, 15))(self, a0);
}
static void sv_4_16(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, uint64_t))y0s_vt(self, 16))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_4_16(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, uint64_t))y0s_vt(self, 16))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_4_17(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, uint64_t))y0s_vt(self, 17))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_4_17(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, uint64_t))y0s_vt(self, 17))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_4_18(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t ret = ARG(c, 1);
    uint64_t a0 = (uint64_t)ARG(c, 2);
    int32_t a1 = (int32_t)ARG(c, 3);
    uint64_t r = ((uint64_t (*)(void*, uint64_t, int32_t))y0s_vt(self, 18))(self, a0, a1);
    memcpy((void*)ret, &r, 8);
    RET(c, ret);
}
static void sf_4_18(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    uint64_t r = ((uint64_t (*)(void*, uint64_t, int32_t))y0s_vt(self, 18))(self, a0, a1);
    RET(c, r);
}
static void sv_4_19(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* r = ((void* (*)(void*, uint64_t, void*))y0s_vt(self, 19))(self, a0, a1);
    RET(c, (uint64_t)r);
}
static void sf_4_19(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* r = ((void* (*)(void*, uint64_t, void*))y0s_vt(self, 19))(self, a0, a1);
    RET(c, (uint64_t)r);
}
static void sv_4_20(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*, void*))y0s_vt(self, 20))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sf_4_20(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*, void*))y0s_vt(self, 20))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sv_4_21(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, uint64_t))y0s_vt(self, 21))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_4_21(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, uint64_t))y0s_vt(self, 21))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_4_22(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    int32_t a3 = (int32_t)ARG(c, 4);
    void* a4 = (void*)ARG(c, 5);
    int32_t a5 = (int32_t)ARG(c, 6);
    _Bool r = ((_Bool (*)(void*, uint64_t, int32_t, void*, int32_t, void*, int32_t))y0s_vt(self, 22))(self, a0, a1, a2, a3, a4, a5);
    RET(c, (uint8_t)r);
}
static void sf_4_22(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    int32_t a3 = (int32_t)ARG(c, 4);
    void* a4 = (void*)ARG(c, 5);
    int32_t a5 = (int32_t)ARG(c, 6);
    _Bool r = ((_Bool (*)(void*, uint64_t, int32_t, void*, int32_t, void*, int32_t))y0s_vt(self, 22))(self, a0, a1, a2, a3, a4, a5);
    RET(c, (uint8_t)r);
}
static void sv_4_23(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*))y0s_vt(self, 23))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_4_23(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*))y0s_vt(self, 23))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_4_24(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* r = ((void* (*)(void*, uint64_t, uint64_t, void*))y0s_vt(self, 24))(self, a0, a1, a2);
    RET(c, (uint64_t)r);
}
static void sf_4_24(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* r = ((void* (*)(void*, uint64_t, uint64_t, void*))y0s_vt(self, 24))(self, a0, a1, a2);
    RET(c, (uint64_t)r);
}
static void sv_4_25(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    ((void (*)(void*, uint64_t, void*, void*))y0s_vt(self, 25))(self, a0, a1, a2);
}
static void sf_4_25(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    ((void (*)(void*, uint64_t, void*, void*))y0s_vt(self, 25))(self, a0, a1, a2);
}
static void sv_4_26(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*, int32_t))y0s_vt(self, 26))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sf_4_26(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*, int32_t))y0s_vt(self, 26))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sv_4_27(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    int32_t a4 = (int32_t)ARG(c, 5);
    void* a5 = (void*)ARG(c, 6);
    int32_t r = ((int32_t (*)(void*, uint64_t, int32_t, void*, void*, int32_t, void*))y0s_vt(self, 27))(self, a0, a1, a2, a3, a4, a5);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_4_27(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    int32_t a4 = (int32_t)ARG(c, 5);
    void* a5 = (void*)ARG(c, 6);
    int32_t r = ((int32_t (*)(void*, uint64_t, int32_t, void*, void*, int32_t, void*))y0s_vt(self, 27))(self, a0, a1, a2, a3, a4, a5);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_4_28(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, uint64_t))y0s_vt(self, 28))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_4_28(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, uint64_t))y0s_vt(self, 28))(self, a0);
    RET(c, (uint8_t)r);
}
static void sv_4_29(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    uint16_t a2 = (uint16_t)ARG(c, 3);
    uint64_t a3 = (uint64_t)ARG(c, 4);
    ((void (*)(void*, uint64_t, uint32_t, uint16_t, uint64_t))y0s_vt(self, 29))(self, a0, a1, a2, a3);
}
static void sf_4_29(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    uint16_t a2 = (uint16_t)ARG(c, 3);
    uint64_t a3 = (uint64_t)ARG(c, 4);
    ((void (*)(void*, uint64_t, uint32_t, uint16_t, uint64_t))y0s_vt(self, 29))(self, a0, a1, a2, a3);
}
static void sv_4_30(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*, void*, void*))y0s_vt(self, 30))(self, a0, a1, a2, a3);
    RET(c, (uint8_t)r);
}
static void sf_4_30(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*, void*, void*))y0s_vt(self, 30))(self, a0, a1, a2, a3);
    RET(c, (uint8_t)r);
}
static void sv_4_31(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, int32_t))y0s_vt(self, 31))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_4_31(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, int32_t))y0s_vt(self, 31))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_4_32(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, uint64_t))y0s_vt(self, 32))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_4_32(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, uint64_t))y0s_vt(self, 32))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_4_33(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, int32_t))y0s_vt(self, 33))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_4_33(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, int32_t))y0s_vt(self, 33))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_4_34(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    _Bool a1 = (uint8_t)ARG(c, 2) != 0;
    _Bool r = ((_Bool (*)(void*, uint64_t, _Bool))y0s_vt(self, 34))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_4_34(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    _Bool a1 = (uint8_t)ARG(c, 2) != 0;
    _Bool r = ((_Bool (*)(void*, uint64_t, _Bool))y0s_vt(self, 34))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_4_35(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t ret = ARG(c, 1);
    uint64_t a0 = (uint64_t)ARG(c, 2);
    uint64_t r = ((uint64_t (*)(void*, uint64_t))y0s_vt(self, 35))(self, a0);
    memcpy((void*)ret, &r, 8);
    RET(c, ret);
}
static void sf_4_35(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, uint64_t))y0s_vt(self, 35))(self, a0);
    RET(c, r);
}
static void sv_4_36(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, uint64_t))y0s_vt(self, 36))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_4_36(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, uint64_t))y0s_vt(self, 36))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_4_37(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, uint64_t))y0s_vt(self, 37))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_4_37(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, uint64_t))y0s_vt(self, 37))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static const y0_hostfn vt_4[] = { sv_4_0, sv_4_1, sv_4_2, sv_4_3, sv_4_4, sv_4_5, sv_4_6, sv_4_7, sv_4_8, sv_4_9, sv_4_10, sv_4_11, sv_4_12, sv_4_13, sv_4_14, sv_4_15, sv_4_16, sv_4_17, sv_4_18, sv_4_19, sv_4_20, sv_4_21, sv_4_22, sv_4_23, sv_4_24, sv_4_25, sv_4_26, sv_4_27, sv_4_28, sv_4_29, sv_4_30, sv_4_31, sv_4_32, sv_4_33, sv_4_34, sv_4_35, sv_4_36, sv_4_37 };
static void np_5_0(void* self, void* a0, int32_t a1) {
    uint64_t a[] = { 0, (uint64_t)a0, (uint64_t)a1 };
    y0s_guest_vcall(self, 0, 3, a, 0);
}
static void np_5_1(void* self, void* a0, int32_t a1) {
    uint64_t a[] = { 0, (uint64_t)a0, (uint64_t)a1 };
    y0s_guest_vcall(self, 1, 3, a, 0);
}
static void np_5_2(void* self, void* a0, int32_t a1) {
    uint64_t a[] = { 0, (uint64_t)a0, (uint64_t)a1 };
    y0s_guest_vcall(self, 2, 3, a, 0);
}
static const void* const pv_5[] = { (const void*)np_5_0, (const void*)np_5_1, (const void*)np_5_2 };
static void np_6_0(void* self, void* a0) {
    uint64_t a[] = { 0, (uint64_t)a0 };
    y0s_guest_vcall(self, 0, 2, a, 0);
}
static void np_6_1(void* self) {
    uint64_t a[] = { 0 };
    y0s_guest_vcall(self, 1, 1, a, 0);
}
static const void* const pv_6[] = { (const void*)np_6_0, (const void*)np_6_1 };
static void np_7_0(void* self, void* a0, int32_t a1, float a2) {
    uint64_t v2 = 0; memcpy(&v2, &a2, sizeof a2);
    uint64_t a[] = { 0, (uint64_t)a0, (uint64_t)a1, v2 };
    y0s_guest_vcall(self, 0, 4, a, 8);
}
static void np_7_1(void* self) {
    uint64_t a[] = { 0 };
    y0s_guest_vcall(self, 1, 1, a, 0);
}
static void np_7_2(void* self) {
    uint64_t a[] = { 0 };
    y0s_guest_vcall(self, 2, 1, a, 0);
}
static const void* const pv_7[] = { (const void*)np_7_0, (const void*)np_7_1, (const void*)np_7_2 };
static void np_8_0(void* self, void* a0, void* a1) {
    uint64_t a[] = { 0, (uint64_t)a0, (uint64_t)a1 };
    y0s_guest_vcall(self, 0, 3, a, 0);
}
static void np_8_1(void* self) {
    uint64_t a[] = { 0 };
    y0s_guest_vcall(self, 1, 1, a, 0);
}
static void np_8_2(void* self) {
    uint64_t a[] = { 0 };
    y0s_guest_vcall(self, 2, 1, a, 0);
}
static const void* const pv_8[] = { (const void*)np_8_0, (const void*)np_8_1, (const void*)np_8_2 };
static void sv_9_0(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    void* a3 = y0s_proxy(5, ARG(c, 4));
    void* r = ((void* (*)(void*, uint32_t, void*, uint32_t, void*))y0s_vt(self, 0))(self, a0, a1, a2, a3);
    RET(c, (uint64_t)r);
}
static void sf_9_0(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    void* a3 = y0s_proxy(5, ARG(c, 4));
    void* r = ((void* (*)(void*, uint32_t, void*, uint32_t, void*))y0s_vt(self, 0))(self, a0, a1, a2, a3);
    RET(c, (uint64_t)r);
}
static void sv_9_1(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = y0s_proxy(5, ARG(c, 2));
    void* r = ((void* (*)(void*, uint32_t, void*))y0s_vt(self, 1))(self, a0, a1);
    RET(c, (uint64_t)r);
}
static void sf_9_1(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = y0s_proxy(5, ARG(c, 2));
    void* r = ((void* (*)(void*, uint32_t, void*))y0s_vt(self, 1))(self, a0, a1);
    RET(c, (uint64_t)r);
}
static void sv_9_2(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    void* a3 = y0s_proxy(5, ARG(c, 4));
    void* r = ((void* (*)(void*, uint32_t, void*, uint32_t, void*))y0s_vt(self, 2))(self, a0, a1, a2, a3);
    RET(c, (uint64_t)r);
}
static void sf_9_2(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    void* a3 = y0s_proxy(5, ARG(c, 4));
    void* r = ((void* (*)(void*, uint32_t, void*, uint32_t, void*))y0s_vt(self, 2))(self, a0, a1, a2, a3);
    RET(c, (uint64_t)r);
}
static void sv_9_3(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    void* a3 = y0s_proxy(5, ARG(c, 4));
    void* r = ((void* (*)(void*, uint32_t, void*, uint32_t, void*))y0s_vt(self, 3))(self, a0, a1, a2, a3);
    RET(c, (uint64_t)r);
}
static void sf_9_3(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    void* a3 = y0s_proxy(5, ARG(c, 4));
    void* r = ((void* (*)(void*, uint32_t, void*, uint32_t, void*))y0s_vt(self, 3))(self, a0, a1, a2, a3);
    RET(c, (uint64_t)r);
}
static void sv_9_4(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    void* a3 = y0s_proxy(5, ARG(c, 4));
    void* r = ((void* (*)(void*, uint32_t, void*, uint32_t, void*))y0s_vt(self, 4))(self, a0, a1, a2, a3);
    RET(c, (uint64_t)r);
}
static void sf_9_4(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    void* a3 = y0s_proxy(5, ARG(c, 4));
    void* r = ((void* (*)(void*, uint32_t, void*, uint32_t, void*))y0s_vt(self, 4))(self, a0, a1, a2, a3);
    RET(c, (uint64_t)r);
}
static void sv_9_5(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    void* a3 = y0s_proxy(5, ARG(c, 4));
    void* r = ((void* (*)(void*, uint32_t, void*, uint32_t, void*))y0s_vt(self, 5))(self, a0, a1, a2, a3);
    RET(c, (uint64_t)r);
}
static void sf_9_5(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    void* a3 = y0s_proxy(5, ARG(c, 4));
    void* r = ((void* (*)(void*, uint32_t, void*, uint32_t, void*))y0s_vt(self, 5))(self, a0, a1, a2, a3);
    RET(c, (uint64_t)r);
}
static void sv_9_6(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    ((void (*)(void*, void*))y0s_vt(self, 6))(self, a0);
}
static void sf_9_6(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    ((void (*)(void*, void*))y0s_vt(self, 6))(self, a0);
}
static void sv_9_7(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* r = ((void* (*)(void*, void*, int32_t))y0s_vt(self, 7))(self, a0, a1);
    RET(c, (uint64_t)r);
}
static void sf_9_7(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* r = ((void* (*)(void*, void*, int32_t))y0s_vt(self, 7))(self, a0, a1);
    RET(c, (uint64_t)r);
}
static void sv_9_8(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    ((void (*)(void*, void*))y0s_vt(self, 8))(self, a0);
}
static void sf_9_8(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    ((void (*)(void*, void*))y0s_vt(self, 8))(self, a0);
}
static void sv_9_9(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    ((void (*)(void*, void*))y0s_vt(self, 9))(self, a0);
}
static void sf_9_9(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    ((void (*)(void*, void*))y0s_vt(self, 9))(self, a0);
}
static void sv_9_10(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, void*))y0s_vt(self, 10))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_9_10(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, void*))y0s_vt(self, 10))(self, a0);
    RET(c, (uint8_t)r);
}
static void sv_9_11(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, void*))y0s_vt(self, 11))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_9_11(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, void*))y0s_vt(self, 11))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_9_12(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    ((void (*)(void*, void*, int32_t))y0s_vt(self, 12))(self, a0, a1);
}
static void sf_9_12(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    ((void (*)(void*, void*, int32_t))y0s_vt(self, 12))(self, a0, a1);
}
static void sv_9_13(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    uint16_t a1 = (uint16_t)ARG(c, 2);
    void* a2 = y0s_proxy(6, ARG(c, 3));
    int32_t r = ((int32_t (*)(void*, uint32_t, uint16_t, void*))y0s_vt(self, 13))(self, a0, a1, a2);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_9_13(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    uint16_t a1 = (uint16_t)ARG(c, 2);
    void* a2 = y0s_proxy(6, ARG(c, 3));
    int32_t r = ((int32_t (*)(void*, uint32_t, uint16_t, void*))y0s_vt(self, 13))(self, a0, a1, a2);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_9_14(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    uint16_t a1 = (uint16_t)ARG(c, 2);
    void* a2 = y0s_proxy(7, ARG(c, 3));
    int32_t r = ((int32_t (*)(void*, uint32_t, uint16_t, void*))y0s_vt(self, 14))(self, a0, a1, a2);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_9_14(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    uint16_t a1 = (uint16_t)ARG(c, 2);
    void* a2 = y0s_proxy(7, ARG(c, 3));
    int32_t r = ((int32_t (*)(void*, uint32_t, uint16_t, void*))y0s_vt(self, 14))(self, a0, a1, a2);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_9_15(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    uint16_t a1 = (uint16_t)ARG(c, 2);
    void* a2 = y0s_proxy(8, ARG(c, 3));
    int32_t r = ((int32_t (*)(void*, uint32_t, uint16_t, void*))y0s_vt(self, 15))(self, a0, a1, a2);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_9_15(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    uint16_t a1 = (uint16_t)ARG(c, 2);
    void* a2 = y0s_proxy(8, ARG(c, 3));
    int32_t r = ((int32_t (*)(void*, uint32_t, uint16_t, void*))y0s_vt(self, 15))(self, a0, a1, a2);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_9_16(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    ((void (*)(void*, int32_t))y0s_vt(self, 16))(self, a0);
}
static void sf_9_16(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    ((void (*)(void*, int32_t))y0s_vt(self, 16))(self, a0);
}
static const y0_hostfn vt_9[] = { sv_9_0, sv_9_1, sv_9_2, sv_9_3, sv_9_4, sv_9_5, sv_9_6, sv_9_7, sv_9_8, sv_9_9, sv_9_10, sv_9_11, sv_9_12, sv_9_13, sv_9_14, sv_9_15, sv_9_16 };
static void sv_10_0(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    int32_t r = ((int32_t (*)(void*, void*, void*))y0s_vt(self, 0))(self, a0, a1);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_10_0(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    int32_t r = ((int32_t (*)(void*, void*, void*))y0s_vt(self, 0))(self, a0, a1);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_10_1(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    int32_t r = ((int32_t (*)(void*, uint64_t, int32_t, int32_t))y0s_vt(self, 1))(self, a0, a1, a2);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_10_1(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    int32_t r = ((int32_t (*)(void*, uint64_t, int32_t, int32_t))y0s_vt(self, 1))(self, a0, a1, a2);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_10_2(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    int32_t r = ((int32_t (*)(void*, int32_t, int32_t))y0s_vt(self, 2))(self, a0, a1);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_10_2(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    int32_t r = ((int32_t (*)(void*, int32_t, int32_t))y0s_vt(self, 2))(self, a0, a1);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_10_3(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t r = ((int32_t (*)(void*))y0s_vt(self, 3))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_10_3(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t r = ((int32_t (*)(void*))y0s_vt(self, 3))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_10_4(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t r = ((int32_t (*)(void*))y0s_vt(self, 4))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_10_4(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t r = ((int32_t (*)(void*))y0s_vt(self, 4))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_10_5(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    int32_t r = ((int32_t (*)(void*, uint64_t, void*, int32_t))y0s_vt(self, 5))(self, a0, a1, a2);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_10_5(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    int32_t r = ((int32_t (*)(void*, uint64_t, void*, int32_t))y0s_vt(self, 5))(self, a0, a1, a2);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_10_6(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t r = ((int32_t (*)(void*))y0s_vt(self, 6))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_10_6(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t r = ((int32_t (*)(void*))y0s_vt(self, 6))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_10_7(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    int32_t r = ((int32_t (*)(void*, void*, void*))y0s_vt(self, 7))(self, a0, a1);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_10_7(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    int32_t r = ((int32_t (*)(void*, void*, void*))y0s_vt(self, 7))(self, a0, a1);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_10_8(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    int32_t r = ((int32_t (*)(void*, void*, int32_t))y0s_vt(self, 8))(self, a0, a1);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_10_8(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    int32_t r = ((int32_t (*)(void*, void*, int32_t))y0s_vt(self, 8))(self, a0, a1);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_10_9(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    int32_t r = ((int32_t (*)(void*, int32_t, int32_t, int32_t))y0s_vt(self, 9))(self, a0, a1, a2);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_10_9(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    int32_t r = ((int32_t (*)(void*, int32_t, int32_t, int32_t))y0s_vt(self, 9))(self, a0, a1, a2);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_10_10(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, uint64_t))y0s_vt(self, 10))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_10_10(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, uint64_t))y0s_vt(self, 10))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_10_11(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t r = ((int32_t (*)(void*))y0s_vt(self, 11))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_10_11(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t r = ((int32_t (*)(void*))y0s_vt(self, 11))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_10_12(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    int32_t r = ((int32_t (*)(void*, uint64_t, uint64_t, int32_t))y0s_vt(self, 12))(self, a0, a1, a2);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_10_12(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    int32_t r = ((int32_t (*)(void*, uint64_t, uint64_t, int32_t))y0s_vt(self, 12))(self, a0, a1, a2);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_10_13(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, uint64_t))y0s_vt(self, 13))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_10_13(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, uint64_t))y0s_vt(self, 13))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static const y0_hostfn vt_10[] = { sv_10_0, sv_10_1, sv_10_2, sv_10_3, sv_10_4, sv_10_5, sv_10_6, sv_10_7, sv_10_8, sv_10_9, sv_10_10, sv_10_11, sv_10_12, sv_10_13 };
static void sv_11_0(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t r = ((uint32_t (*)(void*))y0s_vt(self, 0))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_11_0(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t r = ((uint32_t (*)(void*))y0s_vt(self, 0))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_11_1(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, uint32_t))y0s_vt(self, 1))(self, a0);
    RET(c, (uint64_t)r);
}
static void sf_11_1(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, uint32_t))y0s_vt(self, 1))(self, a0);
    RET(c, (uint64_t)r);
}
static void sv_11_2(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    uint64_t g2 = ARG(c, 3); uint32_t n2 = g2 ? 1 : 0; void* a2 = y0s_in(211, g2, n2);
    void* a3 = (void*)ARG(c, 4);
    int32_t a4 = (int32_t)ARG(c, 5);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*, void*, void*, int32_t))y0s_vt(self, 2))(self, a0, a1, a2, a3, a4);
    y0s_out(211, g2, a2, n2);
    RET(c, (uint8_t)r);
}
static void sf_11_2(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    uint64_t g2 = ARG(c, 3); uint32_t n2 = g2 ? 1 : 0; void* a2 = y0s_in(211, g2, n2);
    void* a3 = (void*)ARG(c, 4);
    int32_t a4 = (int32_t)ARG(c, 5);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*, void*, void*, int32_t))y0s_vt(self, 2))(self, a0, a1, a2, a3, a4);
    y0s_out(211, g2, a2, n2);
    RET(c, (uint8_t)r);
}
static void sv_11_3(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, uint64_t))y0s_vt(self, 3))(self, a0);
    RET(c, (uint64_t)r);
}
static void sf_11_3(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, uint64_t))y0s_vt(self, 3))(self, a0);
    RET(c, (uint64_t)r);
}
static void sv_11_4(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, void*))y0s_vt(self, 4))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_11_4(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, void*))y0s_vt(self, 4))(self, a0);
    RET(c, (uint8_t)r);
}
static void sv_11_5(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t g0 = ARG(c, 1); uint32_t n0 = g0 ? 1 : 0; void* a0 = y0s_in(211, g0, n0);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, void*, uint32_t))y0s_vt(self, 5))(self, a0, a1);
    y0s_out(211, g0, a0, n0);
    RET(c, (uint8_t)r);
}
static void sf_11_5(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t g0 = ARG(c, 1); uint32_t n0 = g0 ? 1 : 0; void* a0 = y0s_in(211, g0, n0);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, void*, uint32_t))y0s_vt(self, 5))(self, a0, a1);
    y0s_out(211, g0, a0, n0);
    RET(c, (uint8_t)r);
}
static void sv_11_6(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    uint64_t g1 = ARG(c, 2); uint32_t n1 = g1 ? 1 : 0; void* a1 = y0s_in(211, g1, n1);
    void* a2 = (void*)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    uint64_t r = ((uint64_t (*)(void*, uint32_t, void*, void*, void*))y0s_vt(self, 6))(self, a0, a1, a2, a3);
    y0s_out(211, g1, a1, n1);
    RET(c, (uint64_t)r);
}
static void sf_11_6(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    uint64_t g1 = ARG(c, 2); uint32_t n1 = g1 ? 1 : 0; void* a1 = y0s_in(211, g1, n1);
    void* a2 = (void*)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    uint64_t r = ((uint64_t (*)(void*, uint32_t, void*, void*, void*))y0s_vt(self, 6))(self, a0, a1, a2, a3);
    y0s_out(211, g1, a1, n1);
    RET(c, (uint64_t)r);
}
static void sv_11_7(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    ((void (*)(void*, uint64_t, uint64_t))y0s_vt(self, 7))(self, a0, a1);
}
static void sf_11_7(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    ((void (*)(void*, uint64_t, uint64_t))y0s_vt(self, 7))(self, a0, a1);
}
static void sv_11_8(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    ((void (*)(void*, uint64_t, uint64_t))y0s_vt(self, 8))(self, a0, a1);
}
static void sf_11_8(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    ((void (*)(void*, uint64_t, uint64_t))y0s_vt(self, 8))(self, a0, a1);
}
static void sv_11_9(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    uint64_t r = ((uint64_t (*)(void*, uint64_t, uint32_t))y0s_vt(self, 9))(self, a0, a1);
    RET(c, (uint64_t)r);
}
static void sf_11_9(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    uint64_t r = ((uint64_t (*)(void*, uint64_t, uint32_t))y0s_vt(self, 9))(self, a0, a1);
    RET(c, (uint64_t)r);
}
static void sv_11_10(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, uint64_t))y0s_vt(self, 10))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_11_10(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, uint64_t))y0s_vt(self, 10))(self, a0);
    RET(c, (uint8_t)r);
}
static void sv_11_11(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t r0 = ARG(c, 1); y0s_b12 a0; y0s_g2n(211, &a0, (const void*)r0);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    int32_t a3 = (int32_t)ARG(c, 4);
    _Bool r = ((_Bool (*)(void*, y0s_b12, int32_t, void*, int32_t))y0s_vt(self, 11))(self, a0, a1, a2, a3);
    RET(c, (uint8_t)r);
}
static void sf_11_11(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t r0 = ARG(c, 1); y0s_b12 a0; y0s_g2n(211, &a0, (const void*)r0);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    int32_t a3 = (int32_t)ARG(c, 4);
    _Bool r = ((_Bool (*)(void*, y0s_b12, int32_t, void*, int32_t))y0s_vt(self, 11))(self, a0, a1, a2, a3);
    RET(c, (uint8_t)r);
}
static const y0_hostfn vt_11[] = { sv_11_0, sv_11_1, sv_11_2, sv_11_3, sv_11_4, sv_11_5, sv_11_6, sv_11_7, sv_11_8, sv_11_9, sv_11_10, sv_11_11 };
static void sv_12_0(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, void*, void*, int32_t))y0s_vt(self, 0))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sf_12_0(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, void*, void*, int32_t))y0s_vt(self, 0))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sv_12_1(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    int32_t r = ((int32_t (*)(void*, void*, void*, int32_t))y0s_vt(self, 1))(self, a0, a1, a2);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_12_1(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    int32_t r = ((int32_t (*)(void*, void*, void*, int32_t))y0s_vt(self, 1))(self, a0, a1, a2);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_12_2(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    uint64_t r = ((uint64_t (*)(void*, void*, void*, uint32_t))y0s_vt(self, 2))(self, a0, a1, a2);
    RET(c, (uint64_t)r);
}
static void sf_12_2(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    uint64_t r = ((uint64_t (*)(void*, void*, void*, uint32_t))y0s_vt(self, 2))(self, a0, a1, a2);
    RET(c, (uint64_t)r);
}
static void sv_12_3(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    uint64_t r = ((uint64_t (*)(void*, void*, uint32_t, uint32_t))y0s_vt(self, 3))(self, a0, a1, a2);
    RET(c, (uint64_t)r);
}
static void sf_12_3(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    uint64_t r = ((uint64_t (*)(void*, void*, uint32_t, uint32_t))y0s_vt(self, 3))(self, a0, a1, a2);
    RET(c, (uint64_t)r);
}
static void sv_12_4(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*, uint32_t))y0s_vt(self, 4))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sf_12_4(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*, uint32_t))y0s_vt(self, 4))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sv_12_5(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, void*))y0s_vt(self, 5))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_12_5(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, void*))y0s_vt(self, 5))(self, a0);
    RET(c, (uint8_t)r);
}
static void sv_12_6(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, void*))y0s_vt(self, 6))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_12_6(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, void*))y0s_vt(self, 6))(self, a0);
    RET(c, (uint8_t)r);
}
static void sv_12_7(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, void*))y0s_vt(self, 7))(self, a0);
    RET(c, (uint64_t)r);
}
static void sf_12_7(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, void*))y0s_vt(self, 7))(self, a0);
    RET(c, (uint64_t)r);
}
static void sv_12_8(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, void*, int32_t))y0s_vt(self, 8))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_12_8(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, void*, int32_t))y0s_vt(self, 8))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_12_9(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, void*))y0s_vt(self, 9))(self, a0);
    RET(c, (uint64_t)r);
}
static void sf_12_9(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, void*))y0s_vt(self, 9))(self, a0);
    RET(c, (uint64_t)r);
}
static void sv_12_10(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*, int32_t))y0s_vt(self, 10))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sf_12_10(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*, int32_t))y0s_vt(self, 10))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sv_12_11(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, uint64_t))y0s_vt(self, 11))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_12_11(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, uint64_t))y0s_vt(self, 11))(self, a0);
    RET(c, (uint8_t)r);
}
static void sv_12_12(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, uint64_t))y0s_vt(self, 12))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_12_12(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, uint64_t))y0s_vt(self, 12))(self, a0);
    RET(c, (uint8_t)r);
}
static void sv_12_13(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, void*))y0s_vt(self, 13))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_12_13(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, void*))y0s_vt(self, 13))(self, a0);
    RET(c, (uint8_t)r);
}
static void sv_12_14(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, void*))y0s_vt(self, 14))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_12_14(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, void*))y0s_vt(self, 14))(self, a0);
    RET(c, (uint8_t)r);
}
static void sv_12_15(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, void*))y0s_vt(self, 15))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_12_15(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, void*))y0s_vt(self, 15))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_12_16(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int64_t r = ((int64_t (*)(void*, void*))y0s_vt(self, 16))(self, a0);
    RET(c, (uint64_t)r);
}
static void sf_12_16(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int64_t r = ((int64_t (*)(void*, void*))y0s_vt(self, 16))(self, a0);
    RET(c, (uint64_t)r);
}
static void sv_12_17(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, void*))y0s_vt(self, 17))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_12_17(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, void*))y0s_vt(self, 17))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_12_18(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t r = ((int32_t (*)(void*))y0s_vt(self, 18))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_12_18(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t r = ((int32_t (*)(void*))y0s_vt(self, 18))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_12_19(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* r = ((void* (*)(void*, int32_t, void*))y0s_vt(self, 19))(self, a0, a1);
    RET(c, (uint64_t)r);
}
static void sf_12_19(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* r = ((void* (*)(void*, int32_t, void*))y0s_vt(self, 19))(self, a0, a1);
    RET(c, (uint64_t)r);
}
static void sv_12_20(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, void*, void*))y0s_vt(self, 20))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_12_20(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, void*, void*))y0s_vt(self, 20))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_12_21(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 21))(self);
    RET(c, (uint8_t)r);
}
static void sf_12_21(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 21))(self);
    RET(c, (uint8_t)r);
}
static void sv_12_22(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 22))(self);
    RET(c, (uint8_t)r);
}
static void sf_12_22(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 22))(self);
    RET(c, (uint8_t)r);
}
static void sv_12_23(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool a0 = (uint8_t)ARG(c, 1) != 0;
    ((void (*)(void*, _Bool))y0s_vt(self, 23))(self, a0);
}
static void sf_12_23(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool a0 = (uint8_t)ARG(c, 1) != 0;
    ((void (*)(void*, _Bool))y0s_vt(self, 23))(self, a0);
}
static void sv_12_24(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    uint64_t r = ((uint64_t (*)(void*, uint64_t, uint32_t))y0s_vt(self, 24))(self, a0, a1);
    RET(c, (uint64_t)r);
}
static void sf_12_24(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    uint64_t r = ((uint64_t (*)(void*, uint64_t, uint32_t))y0s_vt(self, 24))(self, a0, a1);
    RET(c, (uint64_t)r);
}
static void sv_12_25(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*, void*))y0s_vt(self, 25))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sf_12_25(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*, void*))y0s_vt(self, 25))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sv_12_26(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    void* a4 = (void*)ARG(c, 5);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*, void*, void*, void*))y0s_vt(self, 26))(self, a0, a1, a2, a3, a4);
    RET(c, (uint8_t)r);
}
static void sf_12_26(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    void* a4 = (void*)ARG(c, 5);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*, void*, void*, void*))y0s_vt(self, 26))(self, a0, a1, a2, a3, a4);
    RET(c, (uint8_t)r);
}
static void sv_12_27(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    uint32_t a3 = (uint32_t)ARG(c, 4);
    int32_t a4 = (int32_t)ARG(c, 5);
    int32_t r = ((int32_t (*)(void*, uint64_t, void*, int32_t, uint32_t, int32_t))y0s_vt(self, 27))(self, a0, a1, a2, a3, a4);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_12_27(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    uint32_t a3 = (uint32_t)ARG(c, 4);
    int32_t a4 = (int32_t)ARG(c, 5);
    int32_t r = ((int32_t (*)(void*, uint64_t, void*, int32_t, uint32_t, int32_t))y0s_vt(self, 27))(self, a0, a1, a2, a3, a4);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_12_28(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t r = ((int32_t (*)(void*))y0s_vt(self, 28))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_12_28(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t r = ((int32_t (*)(void*))y0s_vt(self, 28))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_12_29(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, int32_t))y0s_vt(self, 29))(self, a0);
    RET(c, (uint64_t)r);
}
static void sf_12_29(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, int32_t))y0s_vt(self, 29))(self, a0);
    RET(c, (uint64_t)r);
}
static void sv_12_30(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    void* a4 = (void*)ARG(c, 5);
    int32_t a5 = (int32_t)ARG(c, 6);
    uint64_t g6 = ARG(c, 7); uint32_t n6 = g6 ? 1 : 0; void* a6 = y0s_in(209, g6, n6);
    int32_t a7 = (int32_t)ARG(c, 8);
    uint64_t r = ((uint64_t (*)(void*, void*, void*, uint32_t, void*, void*, int32_t, void*, int32_t))y0s_vt(self, 30))(self, a0, a1, a2, a3, a4, a5, a6, a7);
    y0s_out(209, g6, a6, n6);
    RET(c, (uint64_t)r);
}
static void sf_12_30(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    void* a4 = (void*)ARG(c, 5);
    int32_t a5 = (int32_t)ARG(c, 6);
    uint64_t g6 = ARG(c, 7); uint32_t n6 = g6 ? 1 : 0; void* a6 = y0s_in(209, g6, n6);
    int32_t a7 = (int32_t)ARG(c, 8);
    uint64_t r = ((uint64_t (*)(void*, void*, void*, uint32_t, void*, void*, int32_t, void*, int32_t))y0s_vt(self, 30))(self, a0, a1, a2, a3, a4, a5, a6, a7);
    y0s_out(209, g6, a6, n6);
    RET(c, (uint64_t)r);
}
static void sv_12_31(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, uint64_t))y0s_vt(self, 31))(self, a0);
    RET(c, (uint64_t)r);
}
static void sf_12_31(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, uint64_t))y0s_vt(self, 31))(self, a0);
    RET(c, (uint64_t)r);
}
static void sv_12_32(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*))y0s_vt(self, 32))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_12_32(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*))y0s_vt(self, 32))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_12_33(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*))y0s_vt(self, 33))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_12_33(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*))y0s_vt(self, 33))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_12_34(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*))y0s_vt(self, 34))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_12_34(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*))y0s_vt(self, 34))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_12_35(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*))y0s_vt(self, 35))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_12_35(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*))y0s_vt(self, 35))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_12_36(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, int32_t))y0s_vt(self, 36))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_12_36(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, int32_t))y0s_vt(self, 36))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_12_37(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t g1 = ARG(c, 2); uint32_t n1 = g1 ? 1 : 0; void* a1 = y0s_in(209, g1, n1);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*))y0s_vt(self, 37))(self, a0, a1);
    y0s_out(209, g1, a1, n1);
    RET(c, (uint8_t)r);
}
static void sf_12_37(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t g1 = ARG(c, 2); uint32_t n1 = g1 ? 1 : 0; void* a1 = y0s_in(209, g1, n1);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*))y0s_vt(self, 37))(self, a0, a1);
    y0s_out(209, g1, a1, n1);
    RET(c, (uint8_t)r);
}
static void sv_12_38(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, uint64_t))y0s_vt(self, 38))(self, a0);
    RET(c, (uint64_t)r);
}
static void sf_12_38(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, uint64_t))y0s_vt(self, 38))(self, a0);
    RET(c, (uint64_t)r);
}
static void sv_12_39(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    uint64_t r = ((uint64_t (*)(void*, uint64_t, uint32_t))y0s_vt(self, 39))(self, a0, a1);
    RET(c, (uint64_t)r);
}
static void sf_12_39(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    uint64_t r = ((uint64_t (*)(void*, uint64_t, uint32_t))y0s_vt(self, 39))(self, a0, a1);
    RET(c, (uint64_t)r);
}
static void sv_12_40(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, uint64_t))y0s_vt(self, 40))(self, a0);
    RET(c, (uint64_t)r);
}
static void sf_12_40(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, uint64_t))y0s_vt(self, 40))(self, a0);
    RET(c, (uint64_t)r);
}
static void sv_12_41(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, uint32_t))y0s_vt(self, 41))(self, a0);
    RET(c, (uint64_t)r);
}
static void sf_12_41(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, uint32_t))y0s_vt(self, 41))(self, a0);
    RET(c, (uint64_t)r);
}
static void sv_12_42(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, uint64_t))y0s_vt(self, 42))(self, a0);
    RET(c, (uint64_t)r);
}
static void sf_12_42(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, uint64_t))y0s_vt(self, 42))(self, a0);
    RET(c, (uint64_t)r);
}
static void sv_12_43(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, uint32_t))y0s_vt(self, 43))(self, a0);
    RET(c, (uint64_t)r);
}
static void sf_12_43(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, uint32_t))y0s_vt(self, 43))(self, a0);
    RET(c, (uint64_t)r);
}
static void sv_12_44(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, uint64_t))y0s_vt(self, 44))(self, a0);
    RET(c, (uint64_t)r);
}
static void sf_12_44(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, uint64_t))y0s_vt(self, 44))(self, a0);
    RET(c, (uint64_t)r);
}
static void sv_12_45(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*))y0s_vt(self, 45))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_12_45(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*))y0s_vt(self, 45))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_12_46(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, uint64_t))y0s_vt(self, 46))(self, a0);
    RET(c, (uint64_t)r);
}
static void sf_12_46(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, uint64_t))y0s_vt(self, 46))(self, a0);
    RET(c, (uint64_t)r);
}
static void sv_12_47(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    _Bool a1 = (uint8_t)ARG(c, 2) != 0;
    uint64_t r = ((uint64_t (*)(void*, uint64_t, _Bool))y0s_vt(self, 47))(self, a0, a1);
    RET(c, (uint64_t)r);
}
static void sf_12_47(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    _Bool a1 = (uint8_t)ARG(c, 2) != 0;
    uint64_t r = ((uint64_t (*)(void*, uint64_t, _Bool))y0s_vt(self, 47))(self, a0, a1);
    RET(c, (uint64_t)r);
}
static void sv_12_48(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, uint64_t))y0s_vt(self, 48))(self, a0);
    RET(c, (uint64_t)r);
}
static void sf_12_48(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, uint64_t))y0s_vt(self, 48))(self, a0);
    RET(c, (uint64_t)r);
}
static void sv_12_49(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    uint64_t g2 = ARG(c, 3); uint32_t n2 = g2 ? 1 : 0; void* a2 = y0s_in(209, g2, n2);
    uint64_t g3 = ARG(c, 4); uint32_t n3 = g3 ? 1 : 0; void* a3 = y0s_in(209, g3, n3);
    uint64_t r = ((uint64_t (*)(void*, uint64_t, uint32_t, void*, void*))y0s_vt(self, 49))(self, a0, a1, a2, a3);
    y0s_out(209, g2, a2, n2);
    y0s_out(209, g3, a3, n3);
    RET(c, (uint64_t)r);
}
static void sf_12_49(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    uint64_t g2 = ARG(c, 3); uint32_t n2 = g2 ? 1 : 0; void* a2 = y0s_in(209, g2, n2);
    uint64_t g3 = ARG(c, 4); uint32_t n3 = g3 ? 1 : 0; void* a3 = y0s_in(209, g3, n3);
    uint64_t r = ((uint64_t (*)(void*, uint64_t, uint32_t, void*, void*))y0s_vt(self, 49))(self, a0, a1, a2, a3);
    y0s_out(209, g2, a2, n2);
    y0s_out(209, g3, a3, n3);
    RET(c, (uint64_t)r);
}
static void sv_12_50(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    uint32_t a4 = (uint32_t)ARG(c, 5);
    void* a5 = (void*)ARG(c, 6);
    void* a6 = (void*)ARG(c, 7);
    int32_t a7 = (int32_t)ARG(c, 8);
    uint64_t g8 = ARG(c, 9); uint32_t n8 = g8 ? 1 : 0; void* a8 = y0s_in(209, g8, n8);
    uint64_t r = ((uint64_t (*)(void*, int32_t, void*, void*, void*, uint32_t, void*, void*, int32_t, void*))y0s_vt(self, 50))(self, a0, a1, a2, a3, a4, a5, a6, a7, a8);
    y0s_out(209, g8, a8, n8);
    RET(c, (uint64_t)r);
}
static void sf_12_50(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    uint32_t a4 = (uint32_t)ARG(c, 5);
    void* a5 = (void*)ARG(c, 6);
    void* a6 = (void*)ARG(c, 7);
    int32_t a7 = (int32_t)ARG(c, 8);
    uint64_t g8 = ARG(c, 9); uint32_t n8 = g8 ? 1 : 0; void* a8 = y0s_in(209, g8, n8);
    uint64_t r = ((uint64_t (*)(void*, int32_t, void*, void*, void*, uint32_t, void*, void*, int32_t, void*))y0s_vt(self, 50))(self, a0, a1, a2, a3, a4, a5, a6, a7, a8);
    y0s_out(209, g8, a8, n8);
    RET(c, (uint64_t)r);
}
static void sv_12_51(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    uint64_t r = ((uint64_t (*)(void*, uint64_t, int32_t))y0s_vt(self, 51))(self, a0, a1);
    RET(c, (uint64_t)r);
}
static void sf_12_51(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    uint64_t r = ((uint64_t (*)(void*, uint64_t, int32_t))y0s_vt(self, 51))(self, a0, a1);
    RET(c, (uint64_t)r);
}
static void sv_12_52(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    uint64_t r = ((uint64_t (*)(void*, int32_t, uint32_t))y0s_vt(self, 52))(self, a0, a1);
    RET(c, (uint64_t)r);
}
static void sf_12_52(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    uint64_t r = ((uint64_t (*)(void*, int32_t, uint32_t))y0s_vt(self, 52))(self, a0, a1);
    RET(c, (uint64_t)r);
}
static void sv_12_53(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    uint32_t a3 = (uint32_t)ARG(c, 4);
    uint64_t g4 = ARG(c, 5); uint32_t n4 = g4 ? 1 : 0; void* a4 = y0s_in(209, g4, n4);
    uint64_t g5 = ARG(c, 6); uint32_t n5 = g5 ? 1 : 0; void* a5 = y0s_in(209, g5, n5);
    uint64_t r = ((uint64_t (*)(void*, int32_t, uint32_t, uint32_t, uint32_t, void*, void*))y0s_vt(self, 53))(self, a0, a1, a2, a3, a4, a5);
    y0s_out(209, g4, a4, n4);
    y0s_out(209, g5, a5, n5);
    RET(c, (uint64_t)r);
}
static void sf_12_53(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    uint32_t a3 = (uint32_t)ARG(c, 4);
    uint64_t g4 = ARG(c, 5); uint32_t n4 = g4 ? 1 : 0; void* a4 = y0s_in(209, g4, n4);
    uint64_t g5 = ARG(c, 6); uint32_t n5 = g5 ? 1 : 0; void* a5 = y0s_in(209, g5, n5);
    uint64_t r = ((uint64_t (*)(void*, int32_t, uint32_t, uint32_t, uint32_t, void*, void*))y0s_vt(self, 53))(self, a0, a1, a2, a3, a4, a5);
    y0s_out(209, g4, a4, n4);
    y0s_out(209, g5, a5, n5);
    RET(c, (uint64_t)r);
}
static void sv_12_54(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    uint64_t r = ((uint64_t (*)(void*, uint64_t, void*, uint32_t))y0s_vt(self, 54))(self, a0, a1, a2);
    RET(c, (uint64_t)r);
}
static void sf_12_54(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    uint64_t r = ((uint64_t (*)(void*, uint64_t, void*, uint32_t))y0s_vt(self, 54))(self, a0, a1, a2);
    RET(c, (uint64_t)r);
}
static void sv_12_55(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t r = ((int32_t (*)(void*))y0s_vt(self, 55))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_12_55(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t r = ((int32_t (*)(void*))y0s_vt(self, 55))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_12_56(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* r = ((void* (*)(void*, int32_t, void*, void*))y0s_vt(self, 56))(self, a0, a1, a2);
    RET(c, (uint64_t)r);
}
static void sf_12_56(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* r = ((void* (*)(void*, int32_t, void*, void*))y0s_vt(self, 56))(self, a0, a1, a2);
    RET(c, (uint64_t)r);
}
static void sv_12_57(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 57))(self);
    RET(c, (uint8_t)r);
}
static void sf_12_57(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 57))(self);
    RET(c, (uint8_t)r);
}
static void sv_12_58(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 58))(self);
    RET(c, (uint8_t)r);
}
static void sf_12_58(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 58))(self);
    RET(c, (uint8_t)r);
}
static const y0_hostfn vt_12[] = { sv_12_0, sv_12_1, sv_12_2, sv_12_3, sv_12_4, sv_12_5, sv_12_6, sv_12_7, sv_12_8, sv_12_9, sv_12_10, sv_12_11, sv_12_12, sv_12_13, sv_12_14, sv_12_15, sv_12_16, sv_12_17, sv_12_18, sv_12_19, sv_12_20, sv_12_21, sv_12_22, sv_12_23, sv_12_24, sv_12_25, sv_12_26, sv_12_27, sv_12_28, sv_12_29, sv_12_30, sv_12_31, sv_12_32, sv_12_33, sv_12_34, sv_12_35, sv_12_36, sv_12_37, sv_12_38, sv_12_39, sv_12_40, sv_12_41, sv_12_42, sv_12_43, sv_12_44, sv_12_45, sv_12_46, sv_12_47, sv_12_48, sv_12_49, sv_12_50, sv_12_51, sv_12_52, sv_12_53, sv_12_54, sv_12_55, sv_12_56, sv_12_57, sv_12_58 };
static void sv_13_0(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 0))(self);
    RET(c, (uint8_t)r);
}
static void sf_13_0(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 0))(self);
    RET(c, (uint8_t)r);
}
static void sv_13_1(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, void*, void*))y0s_vt(self, 1))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_13_1(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, void*, void*))y0s_vt(self, 1))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_13_2(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, void*, void*))y0s_vt(self, 2))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_13_2(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, void*, void*))y0s_vt(self, 2))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_13_3(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, void*, int32_t))y0s_vt(self, 3))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_13_3(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, void*, int32_t))y0s_vt(self, 3))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_13_4(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    float a1; memcpy(&a1, &c->xmm[2].f[0], sizeof a1);
    _Bool r = ((_Bool (*)(void*, void*, float))y0s_vt(self, 4))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_13_4(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    float a1; memcpy(&a1, &c->xmm[2].f[0], sizeof a1);
    _Bool r = ((_Bool (*)(void*, void*, float))y0s_vt(self, 4))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_13_5(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    float a1; memcpy(&a1, &c->xmm[2].f[0], sizeof a1);
    double a2; memcpy(&a2, &c->xmm[3].g[0], sizeof a2);
    _Bool r = ((_Bool (*)(void*, void*, float, double))y0s_vt(self, 5))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sf_13_5(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    float a1; memcpy(&a1, &c->xmm[2].f[0], sizeof a1);
    double a2; memcpy(&a2, &c->xmm[3].g[0], sizeof a2);
    _Bool r = ((_Bool (*)(void*, void*, float, double))y0s_vt(self, 5))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sv_13_6(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, void*, void*))y0s_vt(self, 6))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_13_6(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, void*, void*))y0s_vt(self, 6))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_13_7(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, void*))y0s_vt(self, 7))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_13_7(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, void*))y0s_vt(self, 7))(self, a0);
    RET(c, (uint8_t)r);
}
static void sv_13_8(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, void*))y0s_vt(self, 8))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_13_8(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, void*))y0s_vt(self, 8))(self, a0);
    RET(c, (uint8_t)r);
}
static void sv_13_9(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, void*, void*, void*))y0s_vt(self, 9))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sf_13_9(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, void*, void*, void*))y0s_vt(self, 9))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sv_13_10(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 10))(self);
    RET(c, (uint8_t)r);
}
static void sf_13_10(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 10))(self);
    RET(c, (uint8_t)r);
}
static void sv_13_11(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, void*))y0s_vt(self, 11))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_13_11(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, void*))y0s_vt(self, 11))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_13_12(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* r = ((void* (*)(void*, void*, void*))y0s_vt(self, 12))(self, a0, a1);
    RET(c, (uint64_t)r);
}
static void sf_13_12(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* r = ((void* (*)(void*, void*, void*))y0s_vt(self, 12))(self, a0, a1);
    RET(c, (uint64_t)r);
}
static void sv_13_13(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, void*, uint32_t, uint32_t))y0s_vt(self, 13))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sf_13_13(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, void*, uint32_t, uint32_t))y0s_vt(self, 13))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sv_13_14(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t r = ((uint32_t (*)(void*))y0s_vt(self, 14))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_13_14(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t r = ((uint32_t (*)(void*))y0s_vt(self, 14))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_13_15(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* r = ((void* (*)(void*, uint32_t))y0s_vt(self, 15))(self, a0);
    RET(c, (uint64_t)r);
}
static void sf_13_15(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* r = ((void* (*)(void*, uint32_t))y0s_vt(self, 15))(self, a0);
    RET(c, (uint64_t)r);
}
static void sv_13_16(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, uint64_t))y0s_vt(self, 16))(self, a0);
    RET(c, (uint64_t)r);
}
static void sf_13_16(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, uint64_t))y0s_vt(self, 16))(self, a0);
    RET(c, (uint64_t)r);
}
static void sv_13_17(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*, void*))y0s_vt(self, 17))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sf_13_17(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*, void*))y0s_vt(self, 17))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sv_13_18(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*, void*))y0s_vt(self, 18))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sf_13_18(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*, void*))y0s_vt(self, 18))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sv_13_19(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*, void*))y0s_vt(self, 19))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sf_13_19(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*, void*))y0s_vt(self, 19))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sv_13_20(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*, void*, void*))y0s_vt(self, 20))(self, a0, a1, a2, a3);
    RET(c, (uint8_t)r);
}
static void sf_13_20(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*, void*, void*))y0s_vt(self, 20))(self, a0, a1, a2, a3);
    RET(c, (uint8_t)r);
}
static void sv_13_21(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool a0 = (uint8_t)ARG(c, 1) != 0;
    _Bool r = ((_Bool (*)(void*, _Bool))y0s_vt(self, 21))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_13_21(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool a0 = (uint8_t)ARG(c, 1) != 0;
    _Bool r = ((_Bool (*)(void*, _Bool))y0s_vt(self, 21))(self, a0);
    RET(c, (uint8_t)r);
}
static void sv_13_22(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    uint64_t r = ((uint64_t (*)(void*, void*, int32_t, int32_t))y0s_vt(self, 22))(self, a0, a1, a2);
    RET(c, (uint64_t)r);
}
static void sf_13_22(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    uint64_t r = ((uint64_t (*)(void*, void*, int32_t, int32_t))y0s_vt(self, 22))(self, a0, a1, a2);
    RET(c, (uint64_t)r);
}
static void sv_13_23(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, void*))y0s_vt(self, 23))(self, a0);
    RET(c, (uint64_t)r);
}
static void sf_13_23(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, void*))y0s_vt(self, 23))(self, a0);
    RET(c, (uint64_t)r);
}
static void sv_13_24(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* r = ((void* (*)(void*, uint64_t))y0s_vt(self, 24))(self, a0);
    RET(c, (uint64_t)r);
}
static void sf_13_24(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* r = ((void* (*)(void*, uint64_t))y0s_vt(self, 24))(self, a0);
    RET(c, (uint64_t)r);
}
static void sv_13_25(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, uint64_t))y0s_vt(self, 25))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_13_25(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, uint64_t))y0s_vt(self, 25))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_13_26(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, uint64_t))y0s_vt(self, 26))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_13_26(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, uint64_t))y0s_vt(self, 26))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_13_27(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, uint64_t))y0s_vt(self, 27))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_13_27(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, uint64_t))y0s_vt(self, 27))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_13_28(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    int32_t a3 = (int32_t)ARG(c, 4);
    uint64_t r = ((uint64_t (*)(void*, uint64_t, int32_t, int32_t, int32_t))y0s_vt(self, 28))(self, a0, a1, a2, a3);
    RET(c, (uint64_t)r);
}
static void sf_13_28(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    int32_t a3 = (int32_t)ARG(c, 4);
    uint64_t r = ((uint64_t (*)(void*, uint64_t, int32_t, int32_t, int32_t))y0s_vt(self, 28))(self, a0, a1, a2, a3);
    RET(c, (uint64_t)r);
}
static void sv_13_29(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    uint64_t r = ((uint64_t (*)(void*, uint64_t, void*, int32_t))y0s_vt(self, 29))(self, a0, a1, a2);
    RET(c, (uint64_t)r);
}
static void sf_13_29(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    uint64_t r = ((uint64_t (*)(void*, uint64_t, void*, int32_t))y0s_vt(self, 29))(self, a0, a1, a2);
    RET(c, (uint64_t)r);
}
static void sv_13_30(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    uint64_t g2 = ARG(c, 3); uint32_t n2 = g2 ? 1 : 0; void* a2 = y0s_in(98, g2, n2);
    void* a3 = (void*)ARG(c, 4);
    int32_t a4 = (int32_t)ARG(c, 5);
    _Bool r = ((_Bool (*)(void*, uint64_t, int32_t, void*, void*, int32_t))y0s_vt(self, 30))(self, a0, a1, a2, a3, a4);
    y0s_out(98, g2, a2, n2);
    RET(c, (uint8_t)r);
}
static void sf_13_30(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    uint64_t g2 = ARG(c, 3); uint32_t n2 = g2 ? 1 : 0; void* a2 = y0s_in(98, g2, n2);
    void* a3 = (void*)ARG(c, 4);
    int32_t a4 = (int32_t)ARG(c, 5);
    _Bool r = ((_Bool (*)(void*, uint64_t, int32_t, void*, void*, int32_t))y0s_vt(self, 30))(self, a0, a1, a2, a3, a4);
    y0s_out(98, g2, a2, n2);
    RET(c, (uint8_t)r);
}
static void sv_13_31(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    int32_t a4 = (int32_t)ARG(c, 5);
    uint64_t r = ((uint64_t (*)(void*, uint64_t, int32_t, int32_t, void*, int32_t))y0s_vt(self, 31))(self, a0, a1, a2, a3, a4);
    RET(c, (uint64_t)r);
}
static void sf_13_31(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    int32_t a4 = (int32_t)ARG(c, 5);
    uint64_t r = ((uint64_t (*)(void*, uint64_t, int32_t, int32_t, void*, int32_t))y0s_vt(self, 31))(self, a0, a1, a2, a3, a4);
    RET(c, (uint64_t)r);
}
static void sv_13_32(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    uint64_t r = ((uint64_t (*)(void*, uint64_t, uint64_t))y0s_vt(self, 32))(self, a0, a1);
    RET(c, (uint64_t)r);
}
static void sf_13_32(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    uint64_t r = ((uint64_t (*)(void*, uint64_t, uint64_t))y0s_vt(self, 32))(self, a0, a1);
    RET(c, (uint64_t)r);
}
static void sv_13_33(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t r = ((uint64_t (*)(void*))y0s_vt(self, 33))(self);
    RET(c, (uint64_t)r);
}
static void sf_13_33(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t r = ((uint64_t (*)(void*))y0s_vt(self, 33))(self);
    RET(c, (uint64_t)r);
}
static void sv_13_34(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t r = ((uint64_t (*)(void*))y0s_vt(self, 34))(self);
    RET(c, (uint64_t)r);
}
static void sf_13_34(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t r = ((uint64_t (*)(void*))y0s_vt(self, 34))(self);
    RET(c, (uint64_t)r);
}
static void sv_13_35(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    int32_t r = ((int32_t (*)(void*, void*, uint32_t, void*, void*))y0s_vt(self, 35))(self, a0, a1, a2, a3);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_13_35(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    int32_t r = ((int32_t (*)(void*, void*, uint32_t, void*, void*))y0s_vt(self, 35))(self, a0, a1, a2, a3);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_13_36(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    void* a4 = (void*)ARG(c, 5);
    int32_t r = ((int32_t (*)(void*, int32_t, void*, uint32_t, void*, void*))y0s_vt(self, 36))(self, a0, a1, a2, a3, a4);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_13_36(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    void* a4 = (void*)ARG(c, 5);
    int32_t r = ((int32_t (*)(void*, int32_t, void*, uint32_t, void*, void*))y0s_vt(self, 36))(self, a0, a1, a2, a3, a4);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_13_37(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, void*, void*))y0s_vt(self, 37))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_13_37(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, void*, void*))y0s_vt(self, 37))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_13_38(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, int32_t))y0s_vt(self, 38))(self, a0);
    RET(c, (uint64_t)r);
}
static void sf_13_38(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, int32_t))y0s_vt(self, 38))(self, a0);
    RET(c, (uint64_t)r);
}
static void sv_13_39(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, void*, void*))y0s_vt(self, 39))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_13_39(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, void*, void*))y0s_vt(self, 39))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_13_40(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, void*, void*))y0s_vt(self, 40))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_13_40(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, void*, void*))y0s_vt(self, 40))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_13_41(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    int32_t r = ((int32_t (*)(void*, void*, void*, uint32_t))y0s_vt(self, 41))(self, a0, a1, a2);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_13_41(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    int32_t r = ((int32_t (*)(void*, void*, void*, uint32_t))y0s_vt(self, 41))(self, a0, a1, a2);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_13_42(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    int32_t r = ((int32_t (*)(void*, void*, void*, uint32_t))y0s_vt(self, 42))(self, a0, a1, a2);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_13_42(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    int32_t r = ((int32_t (*)(void*, void*, void*, uint32_t))y0s_vt(self, 42))(self, a0, a1, a2);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_13_43(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, void*, void*, void*))y0s_vt(self, 43))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sf_13_43(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, void*, void*, void*))y0s_vt(self, 43))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sv_13_44(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, void*, void*, void*))y0s_vt(self, 44))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sf_13_44(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, void*, void*, void*))y0s_vt(self, 44))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static const y0_hostfn vt_13[] = { sv_13_0, sv_13_2, sv_13_1, sv_13_4, sv_13_3, sv_13_5, sv_13_6, sv_13_7, sv_13_8, sv_13_9, sv_13_10, sv_13_11, sv_13_12, sv_13_13, sv_13_14, sv_13_15, sv_13_16, sv_13_18, sv_13_17, sv_13_19, sv_13_20, sv_13_21, sv_13_22, sv_13_23, sv_13_24, sv_13_25, sv_13_26, sv_13_27, sv_13_28, sv_13_29, sv_13_30, sv_13_31, sv_13_32, sv_13_33, sv_13_34, sv_13_35, sv_13_36, sv_13_37, sv_13_38, sv_13_40, sv_13_39, sv_13_42, sv_13_41, sv_13_44, sv_13_43 };
static void sv_14_0(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 0))(self);
    RET(c, (uint8_t)r);
}
static void sf_14_0(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 0))(self);
    RET(c, (uint8_t)r);
}
static void sv_14_1(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 1))(self);
    RET(c, (uint8_t)r);
}
static void sf_14_1(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 1))(self);
    RET(c, (uint8_t)r);
}
static void sv_14_2(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 2))(self);
    RET(c, (uint8_t)r);
}
static void sf_14_2(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 2))(self);
    RET(c, (uint8_t)r);
}
static void sv_14_3(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 3))(self);
    RET(c, (uint8_t)r);
}
static void sf_14_3(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 3))(self);
    RET(c, (uint8_t)r);
}
static void sv_14_4(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* r = ((void* (*)(void*))y0s_vt(self, 4))(self);
    RET(c, (uint64_t)r);
}
static void sf_14_4(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* r = ((void* (*)(void*))y0s_vt(self, 4))(self);
    RET(c, (uint64_t)r);
}
static void sv_14_5(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* r = ((void* (*)(void*))y0s_vt(self, 5))(self);
    RET(c, (uint64_t)r);
}
static void sf_14_5(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* r = ((void* (*)(void*))y0s_vt(self, 5))(self);
    RET(c, (uint64_t)r);
}
static void sv_14_6(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, uint32_t))y0s_vt(self, 6))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_14_6(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, uint32_t))y0s_vt(self, 6))(self, a0);
    RET(c, (uint8_t)r);
}
static void sv_14_7(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, uint32_t))y0s_vt(self, 7))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_14_7(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, uint32_t))y0s_vt(self, 7))(self, a0);
    RET(c, (uint8_t)r);
}
static void sv_14_8(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    uint32_t r = ((uint32_t (*)(void*, uint32_t))y0s_vt(self, 8))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_14_8(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    uint32_t r = ((uint32_t (*)(void*, uint32_t))y0s_vt(self, 8))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_14_9(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 9))(self);
    RET(c, (uint8_t)r);
}
static void sf_14_9(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 9))(self);
    RET(c, (uint8_t)r);
}
static void sv_14_10(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t r = ((int32_t (*)(void*))y0s_vt(self, 10))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_14_10(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t r = ((int32_t (*)(void*))y0s_vt(self, 10))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_14_11(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    int32_t a4 = (int32_t)ARG(c, 5);
    _Bool r = ((_Bool (*)(void*, int32_t, void*, void*, void*, int32_t))y0s_vt(self, 11))(self, a0, a1, a2, a3, a4);
    RET(c, (uint8_t)r);
}
static void sf_14_11(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    int32_t a4 = (int32_t)ARG(c, 5);
    _Bool r = ((_Bool (*)(void*, int32_t, void*, void*, void*, int32_t))y0s_vt(self, 11))(self, a0, a1, a2, a3, a4);
    RET(c, (uint8_t)r);
}
static void sv_14_12(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    ((void (*)(void*, uint32_t))y0s_vt(self, 12))(self, a0);
}
static void sf_14_12(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    ((void (*)(void*, uint32_t))y0s_vt(self, 12))(self, a0);
}
static void sv_14_13(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    ((void (*)(void*, uint32_t))y0s_vt(self, 13))(self, a0);
}
static void sf_14_13(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    ((void (*)(void*, uint32_t))y0s_vt(self, 13))(self, a0);
}
static void sv_14_14(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    ((void (*)(void*, uint32_t))y0s_vt(self, 14))(self, a0);
}
static void sf_14_14(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    ((void (*)(void*, uint32_t))y0s_vt(self, 14))(self, a0);
}
static void sv_14_15(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, void*, int32_t))y0s_vt(self, 15))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_14_15(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, void*, int32_t))y0s_vt(self, 15))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_14_16(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool a0 = (uint8_t)ARG(c, 1) != 0;
    _Bool r = ((_Bool (*)(void*, _Bool))y0s_vt(self, 16))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_14_16(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool a0 = (uint8_t)ARG(c, 1) != 0;
    _Bool r = ((_Bool (*)(void*, _Bool))y0s_vt(self, 16))(self, a0);
    RET(c, (uint8_t)r);
}
static void sv_14_17(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    uint32_t r = ((uint32_t (*)(void*, uint32_t, void*, uint32_t))y0s_vt(self, 17))(self, a0, a1, a2);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_14_17(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    uint32_t r = ((uint32_t (*)(void*, uint32_t, void*, uint32_t))y0s_vt(self, 17))(self, a0, a1, a2);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_14_18(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    uint32_t r = ((uint32_t (*)(void*, uint32_t, void*, uint32_t))y0s_vt(self, 18))(self, a0, a1, a2);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_14_18(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    uint32_t r = ((uint32_t (*)(void*, uint32_t, void*, uint32_t))y0s_vt(self, 18))(self, a0, a1, a2);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_14_19(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, uint32_t))y0s_vt(self, 19))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_14_19(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, uint32_t))y0s_vt(self, 19))(self, a0);
    RET(c, (uint8_t)r);
}
static void sv_14_20(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t ret = ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*))y0s_vt(self, 20))(self);
    memcpy((void*)ret, &r, 8);
    RET(c, ret);
}
static void sf_14_20(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t r = ((uint64_t (*)(void*))y0s_vt(self, 20))(self);
    RET(c, r);
}
static void sv_14_21(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* r = ((void* (*)(void*, void*))y0s_vt(self, 21))(self, a0);
    RET(c, (uint64_t)r);
}
static void sf_14_21(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* r = ((void* (*)(void*, void*))y0s_vt(self, 21))(self, a0);
    RET(c, (uint64_t)r);
}
static void sv_14_22(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, uint32_t, void*, void*))y0s_vt(self, 22))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sf_14_22(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, uint32_t, void*, void*))y0s_vt(self, 22))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sv_14_23(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t r = ((int32_t (*)(void*))y0s_vt(self, 23))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_14_23(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t r = ((int32_t (*)(void*))y0s_vt(self, 23))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_14_24(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    ((void (*)(void*))y0s_vt(self, 24))(self);
}
static void sf_14_24(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    ((void (*)(void*))y0s_vt(self, 24))(self);
}
static void sv_14_25(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, void*))y0s_vt(self, 25))(self, a0);
    RET(c, (uint64_t)r);
}
static void sf_14_25(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, void*))y0s_vt(self, 25))(self, a0);
    RET(c, (uint64_t)r);
}
static void sv_14_26(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    int32_t r = ((int32_t (*)(void*, void*, int32_t))y0s_vt(self, 26))(self, a0, a1);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_14_26(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    int32_t r = ((int32_t (*)(void*, void*, int32_t))y0s_vt(self, 26))(self, a0, a1);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_14_27(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 27))(self);
    RET(c, (uint8_t)r);
}
static void sf_14_27(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 27))(self);
    RET(c, (uint8_t)r);
}
static void sv_14_28(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, void*, void*))y0s_vt(self, 28))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_14_28(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, void*, void*))y0s_vt(self, 28))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_14_29(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, uint32_t))y0s_vt(self, 29))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_14_29(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, uint32_t))y0s_vt(self, 29))(self, a0);
    RET(c, (uint8_t)r);
}
static const y0_hostfn vt_14[] = { sv_14_0, sv_14_1, sv_14_2, sv_14_3, sv_14_4, sv_14_5, sv_14_6, sv_14_7, sv_14_8, sv_14_9, sv_14_10, sv_14_11, sv_14_12, sv_14_13, sv_14_14, sv_14_15, sv_14_16, sv_14_17, sv_14_18, sv_14_19, sv_14_20, sv_14_21, sv_14_22, sv_14_23, sv_14_24, sv_14_25, sv_14_26, sv_14_27, sv_14_28, sv_14_29 };
static void sv_15_0(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    int32_t a3 = (int32_t)ARG(c, 4);
    int32_t a4 = (int32_t)ARG(c, 5);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*, uint32_t, int32_t, int32_t))y0s_vt(self, 0))(self, a0, a1, a2, a3, a4);
    RET(c, (uint8_t)r);
}
static void sf_15_0(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    int32_t a3 = (int32_t)ARG(c, 4);
    int32_t a4 = (int32_t)ARG(c, 5);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*, uint32_t, int32_t, int32_t))y0s_vt(self, 0))(self, a0, a1, a2, a3, a4);
    RET(c, (uint8_t)r);
}
static void sv_15_1(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, void*, int32_t))y0s_vt(self, 1))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_15_1(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, void*, int32_t))y0s_vt(self, 1))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_15_2(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    int32_t a4 = (int32_t)ARG(c, 5);
    _Bool r = ((_Bool (*)(void*, void*, uint32_t, void*, void*, int32_t))y0s_vt(self, 2))(self, a0, a1, a2, a3, a4);
    RET(c, (uint8_t)r);
}
static void sf_15_2(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    int32_t a4 = (int32_t)ARG(c, 5);
    _Bool r = ((_Bool (*)(void*, void*, uint32_t, void*, void*, int32_t))y0s_vt(self, 2))(self, a0, a1, a2, a3, a4);
    RET(c, (uint8_t)r);
}
static void sv_15_3(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, uint64_t))y0s_vt(self, 3))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_15_3(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, uint64_t))y0s_vt(self, 3))(self, a0);
    RET(c, (uint8_t)r);
}
static void sv_15_4(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, uint64_t))y0s_vt(self, 4))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_15_4(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, uint64_t))y0s_vt(self, 4))(self, a0);
    RET(c, (uint8_t)r);
}
static void sv_15_5(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, int32_t))y0s_vt(self, 5))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_15_5(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, int32_t))y0s_vt(self, 5))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_15_6(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*))y0s_vt(self, 6))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_15_6(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*))y0s_vt(self, 6))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_15_7(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool a0 = (uint8_t)ARG(c, 1) != 0;
    _Bool r = ((_Bool (*)(void*, _Bool))y0s_vt(self, 7))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_15_7(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool a0 = (uint8_t)ARG(c, 1) != 0;
    _Bool r = ((_Bool (*)(void*, _Bool))y0s_vt(self, 7))(self, a0);
    RET(c, (uint8_t)r);
}
static void sv_15_8(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    uint64_t r1 = ARG(c, 2); y0s_b20 a1; y0s_g2n(183, &a1, (const void*)r1);
    uint16_t a2 = (uint16_t)ARG(c, 3);
    _Bool a3 = (uint8_t)ARG(c, 4) != 0;
    uint32_t r = ((uint32_t (*)(void*, int32_t, y0s_b20, uint16_t, _Bool))y0s_vt(self, 8))(self, a0, a1, a2, a3);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_15_8(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    uint64_t r1 = ARG(c, 2); y0s_b20 a1; y0s_g2n(183, &a1, (const void*)r1);
    uint16_t a2 = (uint16_t)ARG(c, 3);
    _Bool a3 = (uint8_t)ARG(c, 4) != 0;
    uint32_t r = ((uint32_t (*)(void*, int32_t, y0s_b20, uint16_t, _Bool))y0s_vt(self, 8))(self, a0, a1, a2, a3);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_15_9(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    _Bool a3 = (uint8_t)ARG(c, 4) != 0;
    uint32_t r = ((uint32_t (*)(void*, uint64_t, int32_t, int32_t, _Bool))y0s_vt(self, 9))(self, a0, a1, a2, a3);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_15_9(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    _Bool a3 = (uint8_t)ARG(c, 4) != 0;
    uint32_t r = ((uint32_t (*)(void*, uint64_t, int32_t, int32_t, _Bool))y0s_vt(self, 9))(self, a0, a1, a2, a3);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_15_10(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t r0 = ARG(c, 1); y0s_b20 a0; y0s_g2n(183, &a0, (const void*)r0);
    uint16_t a1 = (uint16_t)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    uint32_t r = ((uint32_t (*)(void*, y0s_b20, uint16_t, int32_t))y0s_vt(self, 10))(self, a0, a1, a2);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_15_10(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t r0 = ARG(c, 1); y0s_b20 a0; y0s_g2n(183, &a0, (const void*)r0);
    uint16_t a1 = (uint16_t)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    uint32_t r = ((uint32_t (*)(void*, y0s_b20, uint16_t, int32_t))y0s_vt(self, 10))(self, a0, a1, a2);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_15_11(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    _Bool a1 = (uint8_t)ARG(c, 2) != 0;
    _Bool r = ((_Bool (*)(void*, uint32_t, _Bool))y0s_vt(self, 11))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_15_11(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    _Bool a1 = (uint8_t)ARG(c, 2) != 0;
    _Bool r = ((_Bool (*)(void*, uint32_t, _Bool))y0s_vt(self, 11))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_15_12(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    _Bool a1 = (uint8_t)ARG(c, 2) != 0;
    _Bool r = ((_Bool (*)(void*, uint32_t, _Bool))y0s_vt(self, 12))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_15_12(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    _Bool a1 = (uint8_t)ARG(c, 2) != 0;
    _Bool r = ((_Bool (*)(void*, uint32_t, _Bool))y0s_vt(self, 12))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_15_13(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    _Bool a3 = (uint8_t)ARG(c, 4) != 0;
    _Bool r = ((_Bool (*)(void*, uint32_t, void*, uint32_t, _Bool))y0s_vt(self, 13))(self, a0, a1, a2, a3);
    RET(c, (uint8_t)r);
}
static void sf_15_13(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    _Bool a3 = (uint8_t)ARG(c, 4) != 0;
    _Bool r = ((_Bool (*)(void*, uint32_t, void*, uint32_t, _Bool))y0s_vt(self, 13))(self, a0, a1, a2, a3);
    RET(c, (uint8_t)r);
}
static void sv_15_14(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint32_t, void*))y0s_vt(self, 14))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_15_14(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint32_t, void*))y0s_vt(self, 14))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_15_15(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    _Bool r = ((_Bool (*)(void*, uint32_t, void*, uint32_t, void*))y0s_vt(self, 15))(self, a0, a1, a2, a3);
    RET(c, (uint8_t)r);
}
static void sf_15_15(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    _Bool r = ((_Bool (*)(void*, uint32_t, void*, uint32_t, void*))y0s_vt(self, 15))(self, a0, a1, a2, a3);
    RET(c, (uint8_t)r);
}
static void sv_15_16(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, uint32_t, void*, void*))y0s_vt(self, 16))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sf_15_16(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, uint32_t, void*, void*))y0s_vt(self, 16))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sv_15_17(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    void* a4 = (void*)ARG(c, 5);
    _Bool r = ((_Bool (*)(void*, uint32_t, void*, uint32_t, void*, void*))y0s_vt(self, 17))(self, a0, a1, a2, a3, a4);
    RET(c, (uint8_t)r);
}
static void sf_15_17(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    void* a4 = (void*)ARG(c, 5);
    _Bool r = ((_Bool (*)(void*, uint32_t, void*, uint32_t, void*, void*))y0s_vt(self, 17))(self, a0, a1, a2, a3, a4);
    RET(c, (uint8_t)r);
}
static void sv_15_18(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    void* a4 = (void*)ARG(c, 5);
    _Bool r = ((_Bool (*)(void*, uint32_t, void*, void*, void*, void*))y0s_vt(self, 18))(self, a0, a1, a2, a3, a4);
    RET(c, (uint8_t)r);
}
static void sf_15_18(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    void* a4 = (void*)ARG(c, 5);
    _Bool r = ((_Bool (*)(void*, uint32_t, void*, void*, void*, void*))y0s_vt(self, 18))(self, a0, a1, a2, a3, a4);
    RET(c, (uint8_t)r);
}
static void sv_15_19(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, uint32_t, void*, void*))y0s_vt(self, 19))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sf_15_19(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, uint32_t, void*, void*))y0s_vt(self, 19))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sv_15_20(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, uint32_t))y0s_vt(self, 20))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_15_20(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, uint32_t))y0s_vt(self, 20))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_15_21(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, uint32_t))y0s_vt(self, 21))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_15_21(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, uint32_t))y0s_vt(self, 21))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static const y0_hostfn vt_15[] = { sv_15_0, sv_15_1, sv_15_2, sv_15_3, sv_15_4, sv_15_5, sv_15_6, sv_15_7, sv_15_8, sv_15_9, sv_15_10, sv_15_11, sv_15_12, sv_15_13, sv_15_14, sv_15_15, sv_15_16, sv_15_17, sv_15_18, sv_15_19, sv_15_20, sv_15_21 };
static void sv_16_0(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    int32_t a3 = (int32_t)ARG(c, 4);
    uint32_t r = ((uint32_t (*)(void*, void*, uint32_t, int32_t, int32_t))y0s_vt(self, 0))(self, a0, a1, a2, a3);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_16_0(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    int32_t a3 = (int32_t)ARG(c, 4);
    uint32_t r = ((uint32_t (*)(void*, void*, uint32_t, int32_t, int32_t))y0s_vt(self, 0))(self, a0, a1, a2, a3);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_16_1(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    int32_t a3 = (int32_t)ARG(c, 4);
    uint32_t r = ((uint32_t (*)(void*, void*, void*, int32_t, int32_t))y0s_vt(self, 1))(self, a0, a1, a2, a3);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_16_1(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    int32_t a3 = (int32_t)ARG(c, 4);
    uint32_t r = ((uint32_t (*)(void*, void*, void*, int32_t, int32_t))y0s_vt(self, 1))(self, a0, a1, a2, a3);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_16_2(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    ((void (*)(void*))y0s_vt(self, 2))(self);
}
static void sf_16_2(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    ((void (*)(void*))y0s_vt(self, 2))(self);
}
static void sv_16_3(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool a0 = (uint8_t)ARG(c, 1) != 0;
    ((void (*)(void*, _Bool))y0s_vt(self, 3))(self, a0);
}
static void sf_16_3(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool a0 = (uint8_t)ARG(c, 1) != 0;
    ((void (*)(void*, _Bool))y0s_vt(self, 3))(self, a0);
}
static void sv_16_4(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint32_t, void*))y0s_vt(self, 4))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_16_4(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint32_t, void*))y0s_vt(self, 4))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_16_5(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint32_t, uint64_t))y0s_vt(self, 5))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_16_5(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint32_t, uint64_t))y0s_vt(self, 5))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_16_6(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint32_t, uint64_t))y0s_vt(self, 6))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_16_6(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint32_t, uint64_t))y0s_vt(self, 6))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_16_7(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 7))(self);
    RET(c, (uint8_t)r);
}
static void sf_16_7(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 7))(self);
    RET(c, (uint8_t)r);
}
static void sv_16_8(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    uint32_t r = ((uint32_t (*)(void*, int32_t, void*, void*))y0s_vt(self, 8))(self, a0, a1, a2);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_16_8(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    uint32_t r = ((uint32_t (*)(void*, int32_t, void*, void*))y0s_vt(self, 8))(self, a0, a1, a2);
    RET(c, (uint64_t)(uint32_t)r);
}
static const y0_hostfn vt_16[] = { sv_16_0, sv_16_1, sv_16_2, sv_16_3, sv_16_4, sv_16_5, sv_16_6, sv_16_7, sv_16_8 };
static void sv_17_0(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 0))(self);
    RET(c, (uint8_t)r);
}
static void sf_17_0(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 0))(self);
    RET(c, (uint8_t)r);
}
static void sv_17_1(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 1))(self);
    RET(c, (uint8_t)r);
}
static void sf_17_1(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 1))(self);
    RET(c, (uint8_t)r);
}
static void sv_17_2(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t r = ((int32_t (*)(void*))y0s_vt(self, 2))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_17_2(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t r = ((int32_t (*)(void*))y0s_vt(self, 2))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_17_3(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    ((void (*)(void*))y0s_vt(self, 3))(self);
}
static void sf_17_3(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    ((void (*)(void*))y0s_vt(self, 3))(self);
}
static void sv_17_4(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    ((void (*)(void*))y0s_vt(self, 4))(self);
}
static void sf_17_4(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    ((void (*)(void*))y0s_vt(self, 4))(self);
}
static void sv_17_5(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    ((void (*)(void*))y0s_vt(self, 5))(self);
}
static void sf_17_5(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    ((void (*)(void*))y0s_vt(self, 5))(self);
}
static void sv_17_6(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    ((void (*)(void*))y0s_vt(self, 6))(self);
}
static void sf_17_6(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    ((void (*)(void*))y0s_vt(self, 6))(self);
}
static void sv_17_7(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    float a0; memcpy(&a0, &c->xmm[1].f[0], sizeof a0);
    ((void (*)(void*, float))y0s_vt(self, 7))(self, a0);
}
static void sf_17_7(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    float a0; memcpy(&a0, &c->xmm[1].f[0], sizeof a0);
    ((void (*)(void*, float))y0s_vt(self, 7))(self, a0);
}
static void sv_17_8(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    float r = ((float (*)(void*))y0s_vt(self, 8))(self);
    memset(&c->xmm[0], 0, 16); memcpy(&c->xmm[0], &r, sizeof r);
}
static void sf_17_8(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    float r = ((float (*)(void*))y0s_vt(self, 8))(self);
    memset(&c->xmm[0], 0, 16); memcpy(&c->xmm[0], &r, sizeof r);
}
static const y0_hostfn vt_17[] = { sv_17_0, sv_17_1, sv_17_2, sv_17_3, sv_17_4, sv_17_5, sv_17_6, sv_17_7, sv_17_8 };
static void sv_18_0(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, void*))y0s_vt(self, 0))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_18_0(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, void*))y0s_vt(self, 0))(self, a0);
    RET(c, (uint8_t)r);
}
static void sv_18_1(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 1))(self);
    RET(c, (uint8_t)r);
}
static void sf_18_1(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 1))(self);
    RET(c, (uint8_t)r);
}
static void sv_18_2(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 2))(self);
    RET(c, (uint8_t)r);
}
static void sf_18_2(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 2))(self);
    RET(c, (uint8_t)r);
}
static void sv_18_3(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool a0 = (uint8_t)ARG(c, 1) != 0;
    _Bool r = ((_Bool (*)(void*, _Bool))y0s_vt(self, 3))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_18_3(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool a0 = (uint8_t)ARG(c, 1) != 0;
    _Bool r = ((_Bool (*)(void*, _Bool))y0s_vt(self, 3))(self, a0);
    RET(c, (uint8_t)r);
}
static void sv_18_4(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, void*))y0s_vt(self, 4))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_18_4(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, void*))y0s_vt(self, 4))(self, a0);
    RET(c, (uint8_t)r);
}
static void sv_18_5(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, void*, uint32_t))y0s_vt(self, 5))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_18_5(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, void*, uint32_t))y0s_vt(self, 5))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_18_6(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool a0 = (uint8_t)ARG(c, 1) != 0;
    _Bool r = ((_Bool (*)(void*, _Bool))y0s_vt(self, 6))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_18_6(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool a0 = (uint8_t)ARG(c, 1) != 0;
    _Bool r = ((_Bool (*)(void*, _Bool))y0s_vt(self, 6))(self, a0);
    RET(c, (uint8_t)r);
}
static void sv_18_7(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool a0 = (uint8_t)ARG(c, 1) != 0;
    _Bool r = ((_Bool (*)(void*, _Bool))y0s_vt(self, 7))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_18_7(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool a0 = (uint8_t)ARG(c, 1) != 0;
    _Bool r = ((_Bool (*)(void*, _Bool))y0s_vt(self, 7))(self, a0);
    RET(c, (uint8_t)r);
}
static void sv_18_8(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool a0 = (uint8_t)ARG(c, 1) != 0;
    _Bool r = ((_Bool (*)(void*, _Bool))y0s_vt(self, 8))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_18_8(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool a0 = (uint8_t)ARG(c, 1) != 0;
    _Bool r = ((_Bool (*)(void*, _Bool))y0s_vt(self, 8))(self, a0);
    RET(c, (uint8_t)r);
}
static void sv_18_9(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool a0 = (uint8_t)ARG(c, 1) != 0;
    _Bool r = ((_Bool (*)(void*, _Bool))y0s_vt(self, 9))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_18_9(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool a0 = (uint8_t)ARG(c, 1) != 0;
    _Bool r = ((_Bool (*)(void*, _Bool))y0s_vt(self, 9))(self, a0);
    RET(c, (uint8_t)r);
}
static void sv_18_10(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool a0 = (uint8_t)ARG(c, 1) != 0;
    _Bool r = ((_Bool (*)(void*, _Bool))y0s_vt(self, 10))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_18_10(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool a0 = (uint8_t)ARG(c, 1) != 0;
    _Bool r = ((_Bool (*)(void*, _Bool))y0s_vt(self, 10))(self, a0);
    RET(c, (uint8_t)r);
}
static void sv_18_11(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool a0 = (uint8_t)ARG(c, 1) != 0;
    _Bool r = ((_Bool (*)(void*, _Bool))y0s_vt(self, 11))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_18_11(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool a0 = (uint8_t)ARG(c, 1) != 0;
    _Bool r = ((_Bool (*)(void*, _Bool))y0s_vt(self, 11))(self, a0);
    RET(c, (uint8_t)r);
}
static void sv_18_12(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, int32_t))y0s_vt(self, 12))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_18_12(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, int32_t))y0s_vt(self, 12))(self, a0);
    RET(c, (uint8_t)r);
}
static void sv_18_13(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool a0 = (uint8_t)ARG(c, 1) != 0;
    _Bool r = ((_Bool (*)(void*, _Bool))y0s_vt(self, 13))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_18_13(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool a0 = (uint8_t)ARG(c, 1) != 0;
    _Bool r = ((_Bool (*)(void*, _Bool))y0s_vt(self, 13))(self, a0);
    RET(c, (uint8_t)r);
}
static void sv_18_14(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool a0 = (uint8_t)ARG(c, 1) != 0;
    _Bool r = ((_Bool (*)(void*, _Bool))y0s_vt(self, 14))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_18_14(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool a0 = (uint8_t)ARG(c, 1) != 0;
    _Bool r = ((_Bool (*)(void*, _Bool))y0s_vt(self, 14))(self, a0);
    RET(c, (uint8_t)r);
}
static void sv_18_15(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    float a0; memcpy(&a0, &c->xmm[1].f[0], sizeof a0);
    _Bool r = ((_Bool (*)(void*, float))y0s_vt(self, 15))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_18_15(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    float a0; memcpy(&a0, &c->xmm[1].f[0], sizeof a0);
    _Bool r = ((_Bool (*)(void*, float))y0s_vt(self, 15))(self, a0);
    RET(c, (uint8_t)r);
}
static void sv_18_16(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 16))(self);
    RET(c, (uint8_t)r);
}
static void sf_18_16(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 16))(self);
    RET(c, (uint8_t)r);
}
static void sv_18_17(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool a0 = (uint8_t)ARG(c, 1) != 0;
    _Bool r = ((_Bool (*)(void*, _Bool))y0s_vt(self, 17))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_18_17(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool a0 = (uint8_t)ARG(c, 1) != 0;
    _Bool r = ((_Bool (*)(void*, _Bool))y0s_vt(self, 17))(self, a0);
    RET(c, (uint8_t)r);
}
static void sv_18_18(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, void*))y0s_vt(self, 18))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_18_18(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, void*))y0s_vt(self, 18))(self, a0);
    RET(c, (uint8_t)r);
}
static void sv_18_19(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, int32_t))y0s_vt(self, 19))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_18_19(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, int32_t))y0s_vt(self, 19))(self, a0);
    RET(c, (uint8_t)r);
}
static void sv_18_20(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, void*, uint32_t))y0s_vt(self, 20))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_18_20(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, void*, uint32_t))y0s_vt(self, 20))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_18_21(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 21))(self);
    RET(c, (uint8_t)r);
}
static void sf_18_21(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 21))(self);
    RET(c, (uint8_t)r);
}
static void sv_18_22(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 22))(self);
    RET(c, (uint8_t)r);
}
static void sf_18_22(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 22))(self);
    RET(c, (uint8_t)r);
}
static void sv_18_23(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 23))(self);
    RET(c, (uint8_t)r);
}
static void sf_18_23(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 23))(self);
    RET(c, (uint8_t)r);
}
static void sv_18_24(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, int32_t, int32_t, void*))y0s_vt(self, 24))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sf_18_24(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, int32_t, int32_t, void*))y0s_vt(self, 24))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sv_18_25(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, int32_t))y0s_vt(self, 25))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_18_25(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, int32_t))y0s_vt(self, 25))(self, a0);
    RET(c, (uint8_t)r);
}
static void sv_18_26(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 26))(self);
    RET(c, (uint8_t)r);
}
static void sf_18_26(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 26))(self);
    RET(c, (uint8_t)r);
}
static void sv_18_27(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 27))(self);
    RET(c, (uint8_t)r);
}
static void sf_18_27(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 27))(self);
    RET(c, (uint8_t)r);
}
static void sv_18_28(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 28))(self);
    RET(c, (uint8_t)r);
}
static void sf_18_28(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 28))(self);
    RET(c, (uint8_t)r);
}
static void sv_18_29(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, int32_t, int32_t, void*))y0s_vt(self, 29))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sf_18_29(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, int32_t, int32_t, void*))y0s_vt(self, 29))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sv_18_30(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, int32_t))y0s_vt(self, 30))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_18_30(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, int32_t))y0s_vt(self, 30))(self, a0);
    RET(c, (uint8_t)r);
}
static void sv_18_31(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 31))(self);
    RET(c, (uint8_t)r);
}
static void sf_18_31(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 31))(self);
    RET(c, (uint8_t)r);
}
static const y0_hostfn vt_18[] = { sv_18_0, sv_18_1, sv_18_2, sv_18_3, sv_18_4, sv_18_5, sv_18_6, sv_18_7, sv_18_8, sv_18_9, sv_18_10, sv_18_11, sv_18_12, sv_18_13, sv_18_14, sv_18_15, sv_18_16, sv_18_17, sv_18_18, sv_18_19, sv_18_20, sv_18_21, sv_18_22, sv_18_23, sv_18_24, sv_18_25, sv_18_26, sv_18_27, sv_18_28, sv_18_29, sv_18_30, sv_18_31 };
static void sv_19_0(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    uint32_t r = ((uint32_t (*)(void*, int32_t, void*))y0s_vt(self, 0))(self, a0, a1);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_19_0(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    uint32_t r = ((uint32_t (*)(void*, int32_t, void*))y0s_vt(self, 0))(self, a0, a1);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_19_1(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint32_t, uint64_t))y0s_vt(self, 1))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_19_1(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint32_t, uint64_t))y0s_vt(self, 1))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_19_2(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint32_t, uint32_t))y0s_vt(self, 2))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_19_2(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint32_t, uint32_t))y0s_vt(self, 2))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_19_3(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, uint32_t, void*, void*))y0s_vt(self, 3))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sf_19_3(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, uint32_t, void*, void*))y0s_vt(self, 3))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sv_19_4(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, uint32_t, void*, void*))y0s_vt(self, 4))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sf_19_4(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, uint32_t, void*, void*))y0s_vt(self, 4))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sv_19_5(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint32_t, void*))y0s_vt(self, 5))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_19_5(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint32_t, void*))y0s_vt(self, 5))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_19_6(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint32_t, void*))y0s_vt(self, 6))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_19_6(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint32_t, void*))y0s_vt(self, 6))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_19_7(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, uint32_t))y0s_vt(self, 7))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_19_7(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, uint32_t))y0s_vt(self, 7))(self, a0);
    RET(c, (uint8_t)r);
}
static void sv_19_8(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, uint32_t))y0s_vt(self, 8))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_19_8(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, uint32_t))y0s_vt(self, 8))(self, a0);
    RET(c, (uint8_t)r);
}
static void sv_19_9(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, uint32_t, void*, void*))y0s_vt(self, 9))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sf_19_9(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, uint32_t, void*, void*))y0s_vt(self, 9))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sv_19_10(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    uint32_t a3 = (uint32_t)ARG(c, 4);
    _Bool r = ((_Bool (*)(void*, uint32_t, void*, void*, uint32_t))y0s_vt(self, 10))(self, a0, a1, a2, a3);
    RET(c, (uint8_t)r);
}
static void sf_19_10(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    uint32_t a3 = (uint32_t)ARG(c, 4);
    _Bool r = ((_Bool (*)(void*, uint32_t, void*, void*, uint32_t))y0s_vt(self, 10))(self, a0, a1, a2, a3);
    RET(c, (uint8_t)r);
}
static void sv_19_11(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint32_t, void*))y0s_vt(self, 11))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_19_11(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint32_t, void*))y0s_vt(self, 11))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_19_12(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, uint32_t, void*, uint32_t))y0s_vt(self, 12))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sf_19_12(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, uint32_t, void*, uint32_t))y0s_vt(self, 12))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sv_19_13(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    uint32_t a3 = (uint32_t)ARG(c, 4);
    _Bool r = ((_Bool (*)(void*, uint32_t, uint32_t, void*, uint32_t))y0s_vt(self, 13))(self, a0, a1, a2, a3);
    RET(c, (uint8_t)r);
}
static void sf_19_13(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    uint32_t a3 = (uint32_t)ARG(c, 4);
    _Bool r = ((_Bool (*)(void*, uint32_t, uint32_t, void*, uint32_t))y0s_vt(self, 13))(self, a0, a1, a2, a3);
    RET(c, (uint8_t)r);
}
static void sv_19_14(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, uint32_t))y0s_vt(self, 14))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_19_14(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, uint32_t))y0s_vt(self, 14))(self, a0);
    RET(c, (uint8_t)r);
}
static void sv_19_15(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint32_t, void*))y0s_vt(self, 15))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_19_15(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint32_t, void*))y0s_vt(self, 15))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_19_16(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    uint32_t a3 = (uint32_t)ARG(c, 4);
    _Bool r = ((_Bool (*)(void*, uint32_t, void*, void*, uint32_t))y0s_vt(self, 16))(self, a0, a1, a2, a3);
    RET(c, (uint8_t)r);
}
static void sf_19_16(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    uint32_t a3 = (uint32_t)ARG(c, 4);
    _Bool r = ((_Bool (*)(void*, uint32_t, void*, void*, uint32_t))y0s_vt(self, 16))(self, a0, a1, a2, a3);
    RET(c, (uint8_t)r);
}
static void sv_19_17(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool a0 = (uint8_t)ARG(c, 1) != 0;
    uint32_t r = ((uint32_t (*)(void*, _Bool))y0s_vt(self, 17))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_19_17(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool a0 = (uint8_t)ARG(c, 1) != 0;
    uint32_t r = ((uint32_t (*)(void*, _Bool))y0s_vt(self, 17))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_19_18(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, uint32_t))y0s_vt(self, 18))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_19_18(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, uint32_t))y0s_vt(self, 18))(self, a0);
    RET(c, (uint8_t)r);
}
static void sv_19_19(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    _Bool r = ((_Bool (*)(void*, uint32_t, void*, void*, void*))y0s_vt(self, 19))(self, a0, a1, a2, a3);
    RET(c, (uint8_t)r);
}
static void sf_19_19(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    _Bool r = ((_Bool (*)(void*, uint32_t, void*, void*, void*))y0s_vt(self, 19))(self, a0, a1, a2, a3);
    RET(c, (uint8_t)r);
}
static void sv_19_20(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint32_t, uint32_t))y0s_vt(self, 20))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_19_20(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint32_t, uint32_t))y0s_vt(self, 20))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_19_21(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint32_t, void*))y0s_vt(self, 21))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_19_21(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint32_t, void*))y0s_vt(self, 21))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_19_22(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    _Bool a1 = (uint8_t)ARG(c, 2) != 0;
    _Bool r = ((_Bool (*)(void*, uint32_t, _Bool))y0s_vt(self, 22))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_19_22(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    _Bool a1 = (uint8_t)ARG(c, 2) != 0;
    _Bool r = ((_Bool (*)(void*, uint32_t, _Bool))y0s_vt(self, 22))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_19_23(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint32_t, uint32_t))y0s_vt(self, 23))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_19_23(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint32_t, uint32_t))y0s_vt(self, 23))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_19_24(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint32_t, void*))y0s_vt(self, 24))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_19_24(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint32_t, void*))y0s_vt(self, 24))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static const y0_hostfn vt_19[] = { sv_19_0, sv_19_1, sv_19_2, sv_19_3, sv_19_4, sv_19_5, sv_19_6, sv_19_7, sv_19_8, sv_19_9, sv_19_10, sv_19_11, sv_19_12, sv_19_13, sv_19_14, sv_19_15, sv_19_16, sv_19_17, sv_19_18, sv_19_19, sv_19_20, sv_19_21, sv_19_22, sv_19_23, sv_19_24 };
static void sv_20_0(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool a0 = (uint8_t)ARG(c, 1) != 0;
    _Bool r = ((_Bool (*)(void*, _Bool))y0s_vt(self, 0))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_20_0(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool a0 = (uint8_t)ARG(c, 1) != 0;
    _Bool r = ((_Bool (*)(void*, _Bool))y0s_vt(self, 0))(self, a0);
    RET(c, (uint8_t)r);
}
static void sv_20_1(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 1))(self);
    RET(c, (uint8_t)r);
}
static void sf_20_1(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 1))(self);
    RET(c, (uint8_t)r);
}
static void sv_20_2(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, void*))y0s_vt(self, 2))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_20_2(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, void*))y0s_vt(self, 2))(self, a0);
    RET(c, (uint8_t)r);
}
static void sv_20_3(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool a0 = (uint8_t)ARG(c, 1) != 0;
    ((void (*)(void*, _Bool))y0s_vt(self, 3))(self, a0);
}
static void sf_20_3(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool a0 = (uint8_t)ARG(c, 1) != 0;
    ((void (*)(void*, _Bool))y0s_vt(self, 3))(self, a0);
}
static void sv_20_4(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool a0 = (uint8_t)ARG(c, 1) != 0;
    uint32_t a1 = (uint32_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, _Bool, uint32_t))y0s_vt(self, 4))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_20_4(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool a0 = (uint8_t)ARG(c, 1) != 0;
    uint32_t a1 = (uint32_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, _Bool, uint32_t))y0s_vt(self, 4))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_20_5(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 5))(self);
    RET(c, (uint8_t)r);
}
static void sf_20_5(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 5))(self);
    RET(c, (uint8_t)r);
}
static void sv_20_6(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, void*))y0s_vt(self, 6))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_20_6(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, void*))y0s_vt(self, 6))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_20_7(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    ((void (*)(void*))y0s_vt(self, 7))(self);
}
static void sf_20_7(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    ((void (*)(void*))y0s_vt(self, 7))(self);
}
static void sv_20_8(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = y0s_fnptr("SteamInputActionEventCallbackPointer", "ISteamInput::EnableActionEventCallbacks", ARG(c, 1));
    ((void (*)(void*, void*))y0s_vt(self, 8))(self, a0);
}
static void sf_20_8(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = y0s_fnptr("SteamInputActionEventCallbackPointer", "ISteamInput::EnableActionEventCallbacks", ARG(c, 1));
    ((void (*)(void*, void*))y0s_vt(self, 8))(self, a0);
}
static void sv_20_9(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, void*))y0s_vt(self, 9))(self, a0);
    RET(c, (uint64_t)r);
}
static void sf_20_9(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, void*))y0s_vt(self, 9))(self, a0);
    RET(c, (uint64_t)r);
}
static void sv_20_10(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    ((void (*)(void*, uint64_t, uint64_t))y0s_vt(self, 10))(self, a0, a1);
}
static void sf_20_10(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    ((void (*)(void*, uint64_t, uint64_t))y0s_vt(self, 10))(self, a0, a1);
}
static void sv_20_11(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, uint64_t))y0s_vt(self, 11))(self, a0);
    RET(c, (uint64_t)r);
}
static void sf_20_11(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, uint64_t))y0s_vt(self, 11))(self, a0);
    RET(c, (uint64_t)r);
}
static void sv_20_12(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    ((void (*)(void*, uint64_t, uint64_t))y0s_vt(self, 12))(self, a0, a1);
}
static void sf_20_12(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    ((void (*)(void*, uint64_t, uint64_t))y0s_vt(self, 12))(self, a0, a1);
}
static void sv_20_13(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    ((void (*)(void*, uint64_t, uint64_t))y0s_vt(self, 13))(self, a0, a1);
}
static void sf_20_13(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    ((void (*)(void*, uint64_t, uint64_t))y0s_vt(self, 13))(self, a0, a1);
}
static void sv_20_14(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    ((void (*)(void*, uint64_t))y0s_vt(self, 14))(self, a0);
}
static void sf_20_14(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    ((void (*)(void*, uint64_t))y0s_vt(self, 14))(self, a0);
}
static void sv_20_15(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    int32_t r = ((int32_t (*)(void*, uint64_t, void*))y0s_vt(self, 15))(self, a0, a1);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_20_15(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    int32_t r = ((int32_t (*)(void*, uint64_t, void*))y0s_vt(self, 15))(self, a0, a1);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_20_16(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, void*))y0s_vt(self, 16))(self, a0);
    RET(c, (uint64_t)r);
}
static void sf_20_16(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, void*))y0s_vt(self, 16))(self, a0);
    RET(c, (uint64_t)r);
}
static void sv_20_17(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t ret = ARG(c, 1);
    uint64_t a0 = (uint64_t)ARG(c, 2);
    uint64_t a1 = (uint64_t)ARG(c, 3);
    y0s_b2 r = ((y0s_b2 (*)(void*, uint64_t, uint64_t))y0s_vt(self, 17))(self, a0, a1);
    y0s_n2g(92, (void*)ret, &r);
    RET(c, ret);
}
static void sf_20_17(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    y0s_b2 r = ((y0s_b2 (*)(void*, uint64_t, uint64_t))y0s_vt(self, 17))(self, a0, a1);
    uint64_t v = 0; y0s_n2g(92, &v, &r); RET(c, v);
}
static void sv_20_18(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    uint64_t a2 = (uint64_t)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    int32_t r = ((int32_t (*)(void*, uint64_t, uint64_t, uint64_t, void*))y0s_vt(self, 18))(self, a0, a1, a2, a3);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_20_18(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    uint64_t a2 = (uint64_t)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    int32_t r = ((int32_t (*)(void*, uint64_t, uint64_t, uint64_t, void*))y0s_vt(self, 18))(self, a0, a1, a2, a3);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_20_19(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* r = ((void* (*)(void*, uint64_t))y0s_vt(self, 19))(self, a0);
    RET(c, (uint64_t)r);
}
static void sf_20_19(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* r = ((void* (*)(void*, uint64_t))y0s_vt(self, 19))(self, a0);
    RET(c, (uint64_t)r);
}
static void sv_20_20(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, void*))y0s_vt(self, 20))(self, a0);
    RET(c, (uint64_t)r);
}
static void sf_20_20(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, void*))y0s_vt(self, 20))(self, a0);
    RET(c, (uint64_t)r);
}
static void sv_20_21(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t ret = ARG(c, 1);
    uint64_t a0 = (uint64_t)ARG(c, 2);
    uint64_t a1 = (uint64_t)ARG(c, 3);
    y0s_b13 r = ((y0s_b13 (*)(void*, uint64_t, uint64_t))y0s_vt(self, 21))(self, a0, a1);
    y0s_n2g(91, (void*)ret, &r);
    RET(c, ret);
}
static void sf_20_21(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 1));
    uint64_t ret = ARG(c, 0);
    uint64_t a0 = (uint64_t)ARG(c, 2);
    uint64_t a1 = (uint64_t)ARG(c, 3);
    y0s_b13 r = ((y0s_b13 (*)(void*, uint64_t, uint64_t))y0s_vt(self, 21))(self, a0, a1);
    y0s_n2g(91, (void*)ret, &r);
    RET(c, ret);
}
static void sv_20_22(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    uint64_t a2 = (uint64_t)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    int32_t r = ((int32_t (*)(void*, uint64_t, uint64_t, uint64_t, void*))y0s_vt(self, 22))(self, a0, a1, a2, a3);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_20_22(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    uint64_t a2 = (uint64_t)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    int32_t r = ((int32_t (*)(void*, uint64_t, uint64_t, uint64_t, void*))y0s_vt(self, 22))(self, a0, a1, a2, a3);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_20_23(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    void* r = ((void* (*)(void*, int32_t, int32_t, uint32_t))y0s_vt(self, 23))(self, a0, a1, a2);
    RET(c, (uint64_t)r);
}
static void sf_20_23(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    void* r = ((void* (*)(void*, int32_t, int32_t, uint32_t))y0s_vt(self, 23))(self, a0, a1, a2);
    RET(c, (uint64_t)r);
}
static void sv_20_24(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    void* r = ((void* (*)(void*, int32_t, uint32_t))y0s_vt(self, 24))(self, a0, a1);
    RET(c, (uint64_t)r);
}
static void sf_20_24(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    void* r = ((void* (*)(void*, int32_t, uint32_t))y0s_vt(self, 24))(self, a0, a1);
    RET(c, (uint64_t)r);
}
static void sv_20_25(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    void* r = ((void* (*)(void*, int32_t))y0s_vt(self, 25))(self, a0);
    RET(c, (uint64_t)r);
}
static void sf_20_25(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    void* r = ((void* (*)(void*, int32_t))y0s_vt(self, 25))(self, a0);
    RET(c, (uint64_t)r);
}
static void sv_20_26(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    void* r = ((void* (*)(void*, int32_t))y0s_vt(self, 26))(self, a0);
    RET(c, (uint64_t)r);
}
static void sf_20_26(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    void* r = ((void* (*)(void*, int32_t))y0s_vt(self, 26))(self, a0);
    RET(c, (uint64_t)r);
}
static void sv_20_27(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* r = ((void* (*)(void*, uint64_t))y0s_vt(self, 27))(self, a0);
    RET(c, (uint64_t)r);
}
static void sf_20_27(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* r = ((void* (*)(void*, uint64_t))y0s_vt(self, 27))(self, a0);
    RET(c, (uint64_t)r);
}
static void sv_20_28(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    ((void (*)(void*, uint64_t, uint64_t))y0s_vt(self, 28))(self, a0, a1);
}
static void sf_20_28(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    ((void (*)(void*, uint64_t, uint64_t))y0s_vt(self, 28))(self, a0, a1);
}
static void sv_20_29(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t ret = ARG(c, 1);
    uint64_t a0 = (uint64_t)ARG(c, 2);
    y0s_b40 r = ((y0s_b40 (*)(void*, uint64_t))y0s_vt(self, 29))(self, a0);
    y0s_n2g(94, (void*)ret, &r);
    RET(c, ret);
}
static void sf_20_29(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 1));
    uint64_t ret = ARG(c, 0);
    uint64_t a0 = (uint64_t)ARG(c, 2);
    y0s_b40 r = ((y0s_b40 (*)(void*, uint64_t))y0s_vt(self, 29))(self, a0);
    y0s_n2g(94, (void*)ret, &r);
    RET(c, ret);
}
static void sv_20_30(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint16_t a1 = (uint16_t)ARG(c, 2);
    uint16_t a2 = (uint16_t)ARG(c, 3);
    ((void (*)(void*, uint64_t, uint16_t, uint16_t))y0s_vt(self, 30))(self, a0, a1, a2);
}
static void sf_20_30(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint16_t a1 = (uint16_t)ARG(c, 2);
    uint16_t a2 = (uint16_t)ARG(c, 3);
    ((void (*)(void*, uint64_t, uint16_t, uint16_t))y0s_vt(self, 30))(self, a0, a1, a2);
}
static void sv_20_31(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint16_t a1 = (uint16_t)ARG(c, 2);
    uint16_t a2 = (uint16_t)ARG(c, 3);
    uint16_t a3 = (uint16_t)ARG(c, 4);
    uint16_t a4 = (uint16_t)ARG(c, 5);
    ((void (*)(void*, uint64_t, uint16_t, uint16_t, uint16_t, uint16_t))y0s_vt(self, 31))(self, a0, a1, a2, a3, a4);
}
static void sf_20_31(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint16_t a1 = (uint16_t)ARG(c, 2);
    uint16_t a2 = (uint16_t)ARG(c, 3);
    uint16_t a3 = (uint16_t)ARG(c, 4);
    uint16_t a4 = (uint16_t)ARG(c, 5);
    ((void (*)(void*, uint64_t, uint16_t, uint16_t, uint16_t, uint16_t))y0s_vt(self, 31))(self, a0, a1, a2, a3, a4);
}
static void sv_20_32(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    uint8_t a2 = (uint8_t)ARG(c, 3);
    int8_t a3 = (int8_t)ARG(c, 4);
    uint8_t a4 = (uint8_t)ARG(c, 5);
    int8_t a5 = (int8_t)ARG(c, 6);
    ((void (*)(void*, uint64_t, int32_t, uint8_t, int8_t, uint8_t, int8_t))y0s_vt(self, 32))(self, a0, a1, a2, a3, a4, a5);
}
static void sf_20_32(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    uint8_t a2 = (uint8_t)ARG(c, 3);
    int8_t a3 = (int8_t)ARG(c, 4);
    uint8_t a4 = (uint8_t)ARG(c, 5);
    int8_t a5 = (int8_t)ARG(c, 6);
    ((void (*)(void*, uint64_t, int32_t, uint8_t, int8_t, uint8_t, int8_t))y0s_vt(self, 32))(self, a0, a1, a2, a3, a4, a5);
}
static void sv_20_33(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint8_t a1 = (uint8_t)ARG(c, 2);
    uint8_t a2 = (uint8_t)ARG(c, 3);
    uint8_t a3 = (uint8_t)ARG(c, 4);
    uint32_t a4 = (uint32_t)ARG(c, 5);
    ((void (*)(void*, uint64_t, uint8_t, uint8_t, uint8_t, uint32_t))y0s_vt(self, 33))(self, a0, a1, a2, a3, a4);
}
static void sf_20_33(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint8_t a1 = (uint8_t)ARG(c, 2);
    uint8_t a2 = (uint8_t)ARG(c, 3);
    uint8_t a3 = (uint8_t)ARG(c, 4);
    uint32_t a4 = (uint32_t)ARG(c, 5);
    ((void (*)(void*, uint64_t, uint8_t, uint8_t, uint8_t, uint32_t))y0s_vt(self, 33))(self, a0, a1, a2, a3, a4);
}
static void sv_20_34(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    uint16_t a2 = (uint16_t)ARG(c, 3);
    ((void (*)(void*, uint64_t, int32_t, uint16_t))y0s_vt(self, 34))(self, a0, a1, a2);
}
static void sf_20_34(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    uint16_t a2 = (uint16_t)ARG(c, 3);
    ((void (*)(void*, uint64_t, int32_t, uint16_t))y0s_vt(self, 34))(self, a0, a1, a2);
}
static void sv_20_35(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    uint16_t a2 = (uint16_t)ARG(c, 3);
    uint16_t a3 = (uint16_t)ARG(c, 4);
    uint16_t a4 = (uint16_t)ARG(c, 5);
    uint32_t a5 = (uint32_t)ARG(c, 6);
    ((void (*)(void*, uint64_t, int32_t, uint16_t, uint16_t, uint16_t, uint32_t))y0s_vt(self, 35))(self, a0, a1, a2, a3, a4, a5);
}
static void sf_20_35(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    uint16_t a2 = (uint16_t)ARG(c, 3);
    uint16_t a3 = (uint16_t)ARG(c, 4);
    uint16_t a4 = (uint16_t)ARG(c, 5);
    uint32_t a5 = (uint32_t)ARG(c, 6);
    ((void (*)(void*, uint64_t, int32_t, uint16_t, uint16_t, uint16_t, uint32_t))y0s_vt(self, 35))(self, a0, a1, a2, a3, a4, a5);
}
static void sv_20_36(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, uint64_t))y0s_vt(self, 36))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_20_36(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, uint64_t))y0s_vt(self, 36))(self, a0);
    RET(c, (uint8_t)r);
}
static void sv_20_37(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, uint64_t))y0s_vt(self, 37))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_20_37(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, uint64_t))y0s_vt(self, 37))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_20_38(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, int32_t))y0s_vt(self, 38))(self, a0);
    RET(c, (uint64_t)r);
}
static void sf_20_38(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, int32_t))y0s_vt(self, 38))(self, a0);
    RET(c, (uint64_t)r);
}
static void sv_20_39(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, uint64_t))y0s_vt(self, 39))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_20_39(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, uint64_t))y0s_vt(self, 39))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_20_40(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    void* r = ((void* (*)(void*, int32_t))y0s_vt(self, 40))(self, a0);
    RET(c, (uint64_t)r);
}
static void sf_20_40(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    void* r = ((void* (*)(void*, int32_t))y0s_vt(self, 40))(self, a0);
    RET(c, (uint64_t)r);
}
static void sv_20_41(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    void* r = ((void* (*)(void*, int32_t))y0s_vt(self, 41))(self, a0);
    RET(c, (uint64_t)r);
}
static void sf_20_41(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    void* r = ((void* (*)(void*, int32_t))y0s_vt(self, 41))(self, a0);
    RET(c, (uint64_t)r);
}
static void sv_20_42(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    int32_t r = ((int32_t (*)(void*, uint64_t, int32_t))y0s_vt(self, 42))(self, a0, a1);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_20_42(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    int32_t r = ((int32_t (*)(void*, uint64_t, int32_t))y0s_vt(self, 42))(self, a0, a1);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_20_43(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    int32_t r = ((int32_t (*)(void*, int32_t, int32_t))y0s_vt(self, 43))(self, a0, a1);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_20_43(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    int32_t r = ((int32_t (*)(void*, int32_t, int32_t))y0s_vt(self, 43))(self, a0, a1);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_20_44(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*, void*))y0s_vt(self, 44))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sf_20_44(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*, void*))y0s_vt(self, 44))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sv_20_45(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint32_t r = ((uint32_t (*)(void*, uint64_t))y0s_vt(self, 45))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_20_45(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint32_t r = ((uint32_t (*)(void*, uint64_t))y0s_vt(self, 45))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_20_46(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint16_t r = ((uint16_t (*)(void*))y0s_vt(self, 46))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_20_46(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint16_t r = ((uint16_t (*)(void*))y0s_vt(self, 46))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_20_47(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    ((void (*)(void*, uint64_t, void*))y0s_vt(self, 47))(self, a0, a1);
}
static void sf_20_47(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    ((void (*)(void*, uint64_t, void*))y0s_vt(self, 47))(self, a0, a1);
}
static const y0_hostfn vt_20[] = { sv_20_0, sv_20_1, sv_20_2, sv_20_3, sv_20_4, sv_20_5, sv_20_6, sv_20_7, sv_20_8, sv_20_9, sv_20_10, sv_20_11, sv_20_12, sv_20_13, sv_20_14, sv_20_15, sv_20_16, sv_20_17, sv_20_18, sv_20_19, sv_20_20, sv_20_21, sv_20_22, sv_20_23, sv_20_24, sv_20_25, sv_20_26, sv_20_27, sv_20_28, sv_20_29, sv_20_30, sv_20_31, sv_20_32, sv_20_33, sv_20_34, sv_20_35, sv_20_36, sv_20_37, sv_20_38, sv_20_39, sv_20_40, sv_20_41, sv_20_42, sv_20_43, sv_20_44, sv_20_45, sv_20_46, sv_20_47 };
static void sv_21_0(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 0))(self);
    RET(c, (uint8_t)r);
}
static void sf_21_0(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 0))(self);
    RET(c, (uint8_t)r);
}
static void sv_21_1(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 1))(self);
    RET(c, (uint8_t)r);
}
static void sf_21_1(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 1))(self);
    RET(c, (uint8_t)r);
}
static void sv_21_2(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    ((void (*)(void*))y0s_vt(self, 2))(self);
}
static void sf_21_2(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    ((void (*)(void*))y0s_vt(self, 2))(self);
}
static void sv_21_3(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, void*))y0s_vt(self, 3))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_21_3(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, void*))y0s_vt(self, 3))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_21_4(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, void*))y0s_vt(self, 4))(self, a0);
    RET(c, (uint64_t)r);
}
static void sf_21_4(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, void*))y0s_vt(self, 4))(self, a0);
    RET(c, (uint64_t)r);
}
static void sv_21_5(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    ((void (*)(void*, uint64_t, uint64_t))y0s_vt(self, 5))(self, a0, a1);
}
static void sf_21_5(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    ((void (*)(void*, uint64_t, uint64_t))y0s_vt(self, 5))(self, a0, a1);
}
static void sv_21_6(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, uint64_t))y0s_vt(self, 6))(self, a0);
    RET(c, (uint64_t)r);
}
static void sf_21_6(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, uint64_t))y0s_vt(self, 6))(self, a0);
    RET(c, (uint64_t)r);
}
static void sv_21_7(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    ((void (*)(void*, uint64_t, uint64_t))y0s_vt(self, 7))(self, a0, a1);
}
static void sf_21_7(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    ((void (*)(void*, uint64_t, uint64_t))y0s_vt(self, 7))(self, a0, a1);
}
static void sv_21_8(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    ((void (*)(void*, uint64_t, uint64_t))y0s_vt(self, 8))(self, a0, a1);
}
static void sf_21_8(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    ((void (*)(void*, uint64_t, uint64_t))y0s_vt(self, 8))(self, a0, a1);
}
static void sv_21_9(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    ((void (*)(void*, uint64_t))y0s_vt(self, 9))(self, a0);
}
static void sf_21_9(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    ((void (*)(void*, uint64_t))y0s_vt(self, 9))(self, a0);
}
static void sv_21_10(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    int32_t r = ((int32_t (*)(void*, uint64_t, void*))y0s_vt(self, 10))(self, a0, a1);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_21_10(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    int32_t r = ((int32_t (*)(void*, uint64_t, void*))y0s_vt(self, 10))(self, a0, a1);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_21_11(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, void*))y0s_vt(self, 11))(self, a0);
    RET(c, (uint64_t)r);
}
static void sf_21_11(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, void*))y0s_vt(self, 11))(self, a0);
    RET(c, (uint64_t)r);
}
static void sv_21_12(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t ret = ARG(c, 1);
    uint64_t a0 = (uint64_t)ARG(c, 2);
    uint64_t a1 = (uint64_t)ARG(c, 3);
    y0s_b2 r = ((y0s_b2 (*)(void*, uint64_t, uint64_t))y0s_vt(self, 12))(self, a0, a1);
    y0s_n2g(92, (void*)ret, &r);
    RET(c, ret);
}
static void sf_21_12(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    y0s_b2 r = ((y0s_b2 (*)(void*, uint64_t, uint64_t))y0s_vt(self, 12))(self, a0, a1);
    uint64_t v = 0; y0s_n2g(92, &v, &r); RET(c, v);
}
static void sv_21_13(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    uint64_t a2 = (uint64_t)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    int32_t r = ((int32_t (*)(void*, uint64_t, uint64_t, uint64_t, void*))y0s_vt(self, 13))(self, a0, a1, a2, a3);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_21_13(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    uint64_t a2 = (uint64_t)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    int32_t r = ((int32_t (*)(void*, uint64_t, uint64_t, uint64_t, void*))y0s_vt(self, 13))(self, a0, a1, a2, a3);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_21_14(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, void*))y0s_vt(self, 14))(self, a0);
    RET(c, (uint64_t)r);
}
static void sf_21_14(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, void*))y0s_vt(self, 14))(self, a0);
    RET(c, (uint64_t)r);
}
static void sv_21_15(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t ret = ARG(c, 1);
    uint64_t a0 = (uint64_t)ARG(c, 2);
    uint64_t a1 = (uint64_t)ARG(c, 3);
    y0s_b13 r = ((y0s_b13 (*)(void*, uint64_t, uint64_t))y0s_vt(self, 15))(self, a0, a1);
    y0s_n2g(91, (void*)ret, &r);
    RET(c, ret);
}
static void sf_21_15(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 1));
    uint64_t ret = ARG(c, 0);
    uint64_t a0 = (uint64_t)ARG(c, 2);
    uint64_t a1 = (uint64_t)ARG(c, 3);
    y0s_b13 r = ((y0s_b13 (*)(void*, uint64_t, uint64_t))y0s_vt(self, 15))(self, a0, a1);
    y0s_n2g(91, (void*)ret, &r);
    RET(c, ret);
}
static void sv_21_16(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    uint64_t a2 = (uint64_t)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    int32_t r = ((int32_t (*)(void*, uint64_t, uint64_t, uint64_t, void*))y0s_vt(self, 16))(self, a0, a1, a2, a3);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_21_16(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    uint64_t a2 = (uint64_t)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    int32_t r = ((int32_t (*)(void*, uint64_t, uint64_t, uint64_t, void*))y0s_vt(self, 16))(self, a0, a1, a2, a3);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_21_17(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    void* r = ((void* (*)(void*, int32_t))y0s_vt(self, 17))(self, a0);
    RET(c, (uint64_t)r);
}
static void sf_21_17(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    void* r = ((void* (*)(void*, int32_t))y0s_vt(self, 17))(self, a0);
    RET(c, (uint64_t)r);
}
static void sv_21_18(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    void* r = ((void* (*)(void*, int32_t))y0s_vt(self, 18))(self, a0);
    RET(c, (uint64_t)r);
}
static void sf_21_18(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    void* r = ((void* (*)(void*, int32_t))y0s_vt(self, 18))(self, a0);
    RET(c, (uint64_t)r);
}
static void sv_21_19(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    ((void (*)(void*, uint64_t, uint64_t))y0s_vt(self, 19))(self, a0, a1);
}
static void sf_21_19(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    ((void (*)(void*, uint64_t, uint64_t))y0s_vt(self, 19))(self, a0, a1);
}
static void sv_21_20(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t ret = ARG(c, 1);
    uint64_t a0 = (uint64_t)ARG(c, 2);
    y0s_b40 r = ((y0s_b40 (*)(void*, uint64_t))y0s_vt(self, 20))(self, a0);
    y0s_n2g(94, (void*)ret, &r);
    RET(c, ret);
}
static void sf_21_20(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 1));
    uint64_t ret = ARG(c, 0);
    uint64_t a0 = (uint64_t)ARG(c, 2);
    y0s_b40 r = ((y0s_b40 (*)(void*, uint64_t))y0s_vt(self, 20))(self, a0);
    y0s_n2g(94, (void*)ret, &r);
    RET(c, ret);
}
static void sv_21_21(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    uint16_t a2 = (uint16_t)ARG(c, 3);
    ((void (*)(void*, uint64_t, int32_t, uint16_t))y0s_vt(self, 21))(self, a0, a1, a2);
}
static void sf_21_21(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    uint16_t a2 = (uint16_t)ARG(c, 3);
    ((void (*)(void*, uint64_t, int32_t, uint16_t))y0s_vt(self, 21))(self, a0, a1, a2);
}
static void sv_21_22(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    uint16_t a2 = (uint16_t)ARG(c, 3);
    uint16_t a3 = (uint16_t)ARG(c, 4);
    uint16_t a4 = (uint16_t)ARG(c, 5);
    uint32_t a5 = (uint32_t)ARG(c, 6);
    ((void (*)(void*, uint64_t, int32_t, uint16_t, uint16_t, uint16_t, uint32_t))y0s_vt(self, 22))(self, a0, a1, a2, a3, a4, a5);
}
static void sf_21_22(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    uint16_t a2 = (uint16_t)ARG(c, 3);
    uint16_t a3 = (uint16_t)ARG(c, 4);
    uint16_t a4 = (uint16_t)ARG(c, 5);
    uint32_t a5 = (uint32_t)ARG(c, 6);
    ((void (*)(void*, uint64_t, int32_t, uint16_t, uint16_t, uint16_t, uint32_t))y0s_vt(self, 22))(self, a0, a1, a2, a3, a4, a5);
}
static void sv_21_23(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint16_t a1 = (uint16_t)ARG(c, 2);
    uint16_t a2 = (uint16_t)ARG(c, 3);
    ((void (*)(void*, uint64_t, uint16_t, uint16_t))y0s_vt(self, 23))(self, a0, a1, a2);
}
static void sf_21_23(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint16_t a1 = (uint16_t)ARG(c, 2);
    uint16_t a2 = (uint16_t)ARG(c, 3);
    ((void (*)(void*, uint64_t, uint16_t, uint16_t))y0s_vt(self, 23))(self, a0, a1, a2);
}
static void sv_21_24(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint8_t a1 = (uint8_t)ARG(c, 2);
    uint8_t a2 = (uint8_t)ARG(c, 3);
    uint8_t a3 = (uint8_t)ARG(c, 4);
    uint32_t a4 = (uint32_t)ARG(c, 5);
    ((void (*)(void*, uint64_t, uint8_t, uint8_t, uint8_t, uint32_t))y0s_vt(self, 24))(self, a0, a1, a2, a3, a4);
}
static void sf_21_24(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint8_t a1 = (uint8_t)ARG(c, 2);
    uint8_t a2 = (uint8_t)ARG(c, 3);
    uint8_t a3 = (uint8_t)ARG(c, 4);
    uint32_t a4 = (uint32_t)ARG(c, 5);
    ((void (*)(void*, uint64_t, uint8_t, uint8_t, uint8_t, uint32_t))y0s_vt(self, 24))(self, a0, a1, a2, a3, a4);
}
static void sv_21_25(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, uint64_t))y0s_vt(self, 25))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_21_25(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, uint64_t))y0s_vt(self, 25))(self, a0);
    RET(c, (uint8_t)r);
}
static void sv_21_26(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, uint64_t))y0s_vt(self, 26))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_21_26(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, uint64_t))y0s_vt(self, 26))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_21_27(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, int32_t))y0s_vt(self, 27))(self, a0);
    RET(c, (uint64_t)r);
}
static void sf_21_27(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, int32_t))y0s_vt(self, 27))(self, a0);
    RET(c, (uint64_t)r);
}
static void sv_21_28(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, uint64_t))y0s_vt(self, 28))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_21_28(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, uint64_t))y0s_vt(self, 28))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_21_29(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    void* r = ((void* (*)(void*, int32_t))y0s_vt(self, 29))(self, a0);
    RET(c, (uint64_t)r);
}
static void sf_21_29(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    void* r = ((void* (*)(void*, int32_t))y0s_vt(self, 29))(self, a0);
    RET(c, (uint64_t)r);
}
static void sv_21_30(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    void* r = ((void* (*)(void*, int32_t))y0s_vt(self, 30))(self, a0);
    RET(c, (uint64_t)r);
}
static void sf_21_30(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    void* r = ((void* (*)(void*, int32_t))y0s_vt(self, 30))(self, a0);
    RET(c, (uint64_t)r);
}
static void sv_21_31(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    int32_t r = ((int32_t (*)(void*, uint64_t, int32_t))y0s_vt(self, 31))(self, a0, a1);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_21_31(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    int32_t r = ((int32_t (*)(void*, uint64_t, int32_t))y0s_vt(self, 31))(self, a0, a1);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_21_32(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    int32_t r = ((int32_t (*)(void*, int32_t, int32_t))y0s_vt(self, 32))(self, a0, a1);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_21_32(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    int32_t r = ((int32_t (*)(void*, int32_t, int32_t))y0s_vt(self, 32))(self, a0, a1);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_21_33(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*, void*))y0s_vt(self, 33))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sf_21_33(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*, void*))y0s_vt(self, 33))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static const y0_hostfn vt_21[] = { sv_21_0, sv_21_1, sv_21_2, sv_21_3, sv_21_4, sv_21_5, sv_21_6, sv_21_7, sv_21_8, sv_21_9, sv_21_10, sv_21_11, sv_21_12, sv_21_13, sv_21_14, sv_21_15, sv_21_16, sv_21_17, sv_21_18, sv_21_19, sv_21_20, sv_21_21, sv_21_22, sv_21_23, sv_21_24, sv_21_25, sv_21_26, sv_21_27, sv_21_28, sv_21_29, sv_21_30, sv_21_31, sv_21_32, sv_21_33 };
static void sv_22_0(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    int32_t a3 = (int32_t)ARG(c, 4);
    uint32_t a4 = (uint32_t)ARG(c, 5);
    uint32_t a5 = (uint32_t)ARG(c, 6);
    uint32_t a6 = (uint32_t)ARG(c, 7);
    uint64_t r = ((uint64_t (*)(void*, uint32_t, int32_t, int32_t, int32_t, uint32_t, uint32_t, uint32_t))y0s_vt(self, 0))(self, a0, a1, a2, a3, a4, a5, a6);
    RET(c, (uint64_t)r);
}
static void sf_22_0(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    int32_t a3 = (int32_t)ARG(c, 4);
    uint32_t a4 = (uint32_t)ARG(c, 5);
    uint32_t a5 = (uint32_t)ARG(c, 6);
    uint32_t a6 = (uint32_t)ARG(c, 7);
    uint64_t r = ((uint64_t (*)(void*, uint32_t, int32_t, int32_t, int32_t, uint32_t, uint32_t, uint32_t))y0s_vt(self, 0))(self, a0, a1, a2, a3, a4, a5, a6);
    RET(c, (uint64_t)r);
}
static void sv_22_1(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    uint32_t a3 = (uint32_t)ARG(c, 4);
    uint32_t a4 = (uint32_t)ARG(c, 5);
    uint64_t r = ((uint64_t (*)(void*, int32_t, int32_t, uint32_t, uint32_t, uint32_t))y0s_vt(self, 1))(self, a0, a1, a2, a3, a4);
    RET(c, (uint64_t)r);
}
static void sf_22_1(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    uint32_t a3 = (uint32_t)ARG(c, 4);
    uint32_t a4 = (uint32_t)ARG(c, 5);
    uint64_t r = ((uint64_t (*)(void*, int32_t, int32_t, uint32_t, uint32_t, uint32_t))y0s_vt(self, 1))(self, a0, a1, a2, a3, a4);
    RET(c, (uint64_t)r);
}
static void sv_22_2(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    uint32_t a3 = (uint32_t)ARG(c, 4);
    void* a4 = (void*)ARG(c, 5);
    uint64_t r = ((uint64_t (*)(void*, int32_t, int32_t, uint32_t, uint32_t, void*))y0s_vt(self, 2))(self, a0, a1, a2, a3, a4);
    RET(c, (uint64_t)r);
}
static void sf_22_2(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    uint32_t a3 = (uint32_t)ARG(c, 4);
    void* a4 = (void*)ARG(c, 5);
    uint64_t r = ((uint64_t (*)(void*, int32_t, int32_t, uint32_t, uint32_t, void*))y0s_vt(self, 2))(self, a0, a1, a2, a3, a4);
    RET(c, (uint64_t)r);
}
static void sv_22_3(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    uint64_t r = ((uint64_t (*)(void*, void*, uint32_t))y0s_vt(self, 3))(self, a0, a1);
    RET(c, (uint64_t)r);
}
static void sf_22_3(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    uint64_t r = ((uint64_t (*)(void*, void*, uint32_t))y0s_vt(self, 3))(self, a0, a1);
    RET(c, (uint64_t)r);
}
static void sv_22_4(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, uint64_t))y0s_vt(self, 4))(self, a0);
    RET(c, (uint64_t)r);
}
static void sf_22_4(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, uint64_t))y0s_vt(self, 4))(self, a0);
    RET(c, (uint64_t)r);
}
static void sv_22_5(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    uint64_t g2 = ARG(c, 3); uint32_t n2 = g2 ? 1 : 0; void* a2 = y0s_in(220, g2, n2);
    _Bool r = ((_Bool (*)(void*, uint64_t, uint32_t, void*))y0s_vt(self, 5))(self, a0, a1, a2);
    y0s_out(220, g2, a2, n2);
    RET(c, (uint8_t)r);
}
static void sf_22_5(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    uint64_t g2 = ARG(c, 3); uint32_t n2 = g2 ? 1 : 0; void* a2 = y0s_in(220, g2, n2);
    _Bool r = ((_Bool (*)(void*, uint64_t, uint32_t, void*))y0s_vt(self, 5))(self, a0, a1, a2);
    y0s_out(220, g2, a2, n2);
    RET(c, (uint8_t)r);
}
static void sv_22_6(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    uint32_t r = ((uint32_t (*)(void*, uint64_t, uint32_t))y0s_vt(self, 6))(self, a0, a1);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_22_6(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    uint32_t r = ((uint32_t (*)(void*, uint64_t, uint32_t))y0s_vt(self, 6))(self, a0, a1);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_22_7(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    uint32_t a4 = (uint32_t)ARG(c, 5);
    _Bool r = ((_Bool (*)(void*, uint64_t, uint32_t, uint32_t, void*, uint32_t))y0s_vt(self, 7))(self, a0, a1, a2, a3, a4);
    RET(c, (uint8_t)r);
}
static void sf_22_7(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    uint32_t a4 = (uint32_t)ARG(c, 5);
    _Bool r = ((_Bool (*)(void*, uint64_t, uint32_t, uint32_t, void*, uint32_t))y0s_vt(self, 7))(self, a0, a1, a2, a3, a4);
    RET(c, (uint8_t)r);
}
static void sv_22_8(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    uint32_t a4 = (uint32_t)ARG(c, 5);
    _Bool r = ((_Bool (*)(void*, uint64_t, uint32_t, uint32_t, void*, uint32_t))y0s_vt(self, 8))(self, a0, a1, a2, a3, a4);
    RET(c, (uint8_t)r);
}
static void sf_22_8(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    uint32_t a4 = (uint32_t)ARG(c, 5);
    _Bool r = ((_Bool (*)(void*, uint64_t, uint32_t, uint32_t, void*, uint32_t))y0s_vt(self, 8))(self, a0, a1, a2, a3, a4);
    RET(c, (uint8_t)r);
}
static void sv_22_9(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    uint32_t a3 = (uint32_t)ARG(c, 4);
    _Bool r = ((_Bool (*)(void*, uint64_t, uint32_t, void*, uint32_t))y0s_vt(self, 9))(self, a0, a1, a2, a3);
    RET(c, (uint8_t)r);
}
static void sf_22_9(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    uint32_t a3 = (uint32_t)ARG(c, 4);
    _Bool r = ((_Bool (*)(void*, uint64_t, uint32_t, void*, uint32_t))y0s_vt(self, 9))(self, a0, a1, a2, a3);
    RET(c, (uint8_t)r);
}
static void sv_22_10(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    uint32_t a3 = (uint32_t)ARG(c, 4);
    _Bool r = ((_Bool (*)(void*, uint64_t, uint32_t, void*, uint32_t))y0s_vt(self, 10))(self, a0, a1, a2, a3);
    RET(c, (uint8_t)r);
}
static void sf_22_10(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    uint32_t a3 = (uint32_t)ARG(c, 4);
    _Bool r = ((_Bool (*)(void*, uint64_t, uint32_t, void*, uint32_t))y0s_vt(self, 10))(self, a0, a1, a2, a3);
    RET(c, (uint8_t)r);
}
static void sv_22_11(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    uint32_t a3 = (uint32_t)ARG(c, 4);
    _Bool r = ((_Bool (*)(void*, uint64_t, uint32_t, void*, uint32_t))y0s_vt(self, 11))(self, a0, a1, a2, a3);
    RET(c, (uint8_t)r);
}
static void sf_22_11(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    uint32_t a3 = (uint32_t)ARG(c, 4);
    _Bool r = ((_Bool (*)(void*, uint64_t, uint32_t, void*, uint32_t))y0s_vt(self, 11))(self, a0, a1, a2, a3);
    RET(c, (uint8_t)r);
}
static void sv_22_12(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    _Bool r = ((_Bool (*)(void*, uint64_t, uint32_t, int32_t, void*))y0s_vt(self, 12))(self, a0, a1, a2, a3);
    RET(c, (uint8_t)r);
}
static void sf_22_12(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    _Bool r = ((_Bool (*)(void*, uint64_t, uint32_t, int32_t, void*))y0s_vt(self, 12))(self, a0, a1, a2, a3);
    RET(c, (uint8_t)r);
}
static void sv_22_13(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    uint32_t r = ((uint32_t (*)(void*, uint64_t, uint32_t))y0s_vt(self, 13))(self, a0, a1);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_22_13(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    uint32_t r = ((uint32_t (*)(void*, uint64_t, uint32_t))y0s_vt(self, 13))(self, a0, a1);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_22_14(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    uint32_t a4 = (uint32_t)ARG(c, 5);
    void* a5 = (void*)ARG(c, 6);
    uint32_t a6 = (uint32_t)ARG(c, 7);
    void* a7 = (void*)ARG(c, 8);
    _Bool r = ((_Bool (*)(void*, uint64_t, uint32_t, uint32_t, void*, uint32_t, void*, uint32_t, void*))y0s_vt(self, 14))(self, a0, a1, a2, a3, a4, a5, a6, a7);
    RET(c, (uint8_t)r);
}
static void sf_22_14(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    uint32_t a4 = (uint32_t)ARG(c, 5);
    void* a5 = (void*)ARG(c, 6);
    uint32_t a6 = (uint32_t)ARG(c, 7);
    void* a7 = (void*)ARG(c, 8);
    _Bool r = ((_Bool (*)(void*, uint64_t, uint32_t, uint32_t, void*, uint32_t, void*, uint32_t, void*))y0s_vt(self, 14))(self, a0, a1, a2, a3, a4, a5, a6, a7);
    RET(c, (uint8_t)r);
}
static void sv_22_15(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    uint32_t r = ((uint32_t (*)(void*, uint64_t, uint32_t))y0s_vt(self, 15))(self, a0, a1);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_22_15(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    uint32_t r = ((uint32_t (*)(void*, uint64_t, uint32_t))y0s_vt(self, 15))(self, a0, a1);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_22_16(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    uint32_t a4 = (uint32_t)ARG(c, 5);
    void* a5 = (void*)ARG(c, 6);
    uint32_t a6 = (uint32_t)ARG(c, 7);
    _Bool r = ((_Bool (*)(void*, uint64_t, uint32_t, uint32_t, void*, uint32_t, void*, uint32_t))y0s_vt(self, 16))(self, a0, a1, a2, a3, a4, a5, a6);
    RET(c, (uint8_t)r);
}
static void sf_22_16(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    uint32_t a4 = (uint32_t)ARG(c, 5);
    void* a5 = (void*)ARG(c, 6);
    uint32_t a6 = (uint32_t)ARG(c, 7);
    _Bool r = ((_Bool (*)(void*, uint64_t, uint32_t, uint32_t, void*, uint32_t, void*, uint32_t))y0s_vt(self, 16))(self, a0, a1, a2, a3, a4, a5, a6);
    RET(c, (uint8_t)r);
}
static void sv_22_17(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    uint32_t a4 = (uint32_t)ARG(c, 5);
    _Bool r = ((_Bool (*)(void*, uint64_t, uint32_t, void*, void*, uint32_t))y0s_vt(self, 17))(self, a0, a1, a2, a3, a4);
    RET(c, (uint8_t)r);
}
static void sf_22_17(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    uint32_t a4 = (uint32_t)ARG(c, 5);
    _Bool r = ((_Bool (*)(void*, uint64_t, uint32_t, void*, void*, uint32_t))y0s_vt(self, 17))(self, a0, a1, a2, a3, a4);
    RET(c, (uint8_t)r);
}
static void sv_22_18(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    uint32_t a3 = (uint32_t)ARG(c, 4);
    uint32_t r = ((uint32_t (*)(void*, uint64_t, uint32_t, void*, uint32_t))y0s_vt(self, 18))(self, a0, a1, a2, a3);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_22_18(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    uint32_t a3 = (uint32_t)ARG(c, 4);
    uint32_t r = ((uint32_t (*)(void*, uint64_t, uint32_t, void*, uint32_t))y0s_vt(self, 18))(self, a0, a1, a2, a3);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_22_19(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, uint64_t))y0s_vt(self, 19))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_22_19(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, uint64_t))y0s_vt(self, 19))(self, a0);
    RET(c, (uint8_t)r);
}
static void sv_22_20(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*))y0s_vt(self, 20))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_22_20(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*))y0s_vt(self, 20))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_22_21(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t g1 = ARG(c, 2); uint32_t n1 = g1 ? 1 : 0; void* a1 = y0s_in(209, g1, n1);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*))y0s_vt(self, 21))(self, a0, a1);
    y0s_free(a1);
    RET(c, (uint8_t)r);
}
static void sf_22_21(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t g1 = ARG(c, 2); uint32_t n1 = g1 ? 1 : 0; void* a1 = y0s_in(209, g1, n1);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*))y0s_vt(self, 21))(self, a0, a1);
    y0s_free(a1);
    RET(c, (uint8_t)r);
}
static void sv_22_22(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*))y0s_vt(self, 22))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_22_22(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*))y0s_vt(self, 22))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_22_23(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    _Bool a1 = (uint8_t)ARG(c, 2) != 0;
    _Bool r = ((_Bool (*)(void*, uint64_t, _Bool))y0s_vt(self, 23))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_22_23(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    _Bool a1 = (uint8_t)ARG(c, 2) != 0;
    _Bool r = ((_Bool (*)(void*, uint64_t, _Bool))y0s_vt(self, 23))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_22_24(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    _Bool a1 = (uint8_t)ARG(c, 2) != 0;
    _Bool r = ((_Bool (*)(void*, uint64_t, _Bool))y0s_vt(self, 24))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_22_24(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    _Bool a1 = (uint8_t)ARG(c, 2) != 0;
    _Bool r = ((_Bool (*)(void*, uint64_t, _Bool))y0s_vt(self, 24))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_22_25(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    _Bool a1 = (uint8_t)ARG(c, 2) != 0;
    _Bool r = ((_Bool (*)(void*, uint64_t, _Bool))y0s_vt(self, 25))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_22_25(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    _Bool a1 = (uint8_t)ARG(c, 2) != 0;
    _Bool r = ((_Bool (*)(void*, uint64_t, _Bool))y0s_vt(self, 25))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_22_26(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    _Bool a1 = (uint8_t)ARG(c, 2) != 0;
    _Bool r = ((_Bool (*)(void*, uint64_t, _Bool))y0s_vt(self, 26))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_22_26(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    _Bool a1 = (uint8_t)ARG(c, 2) != 0;
    _Bool r = ((_Bool (*)(void*, uint64_t, _Bool))y0s_vt(self, 26))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_22_27(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    _Bool a1 = (uint8_t)ARG(c, 2) != 0;
    _Bool r = ((_Bool (*)(void*, uint64_t, _Bool))y0s_vt(self, 27))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_22_27(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    _Bool a1 = (uint8_t)ARG(c, 2) != 0;
    _Bool r = ((_Bool (*)(void*, uint64_t, _Bool))y0s_vt(self, 27))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_22_28(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    _Bool a1 = (uint8_t)ARG(c, 2) != 0;
    _Bool r = ((_Bool (*)(void*, uint64_t, _Bool))y0s_vt(self, 28))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_22_28(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    _Bool a1 = (uint8_t)ARG(c, 2) != 0;
    _Bool r = ((_Bool (*)(void*, uint64_t, _Bool))y0s_vt(self, 28))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_22_29(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    _Bool a1 = (uint8_t)ARG(c, 2) != 0;
    _Bool r = ((_Bool (*)(void*, uint64_t, _Bool))y0s_vt(self, 29))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_22_29(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    _Bool a1 = (uint8_t)ARG(c, 2) != 0;
    _Bool r = ((_Bool (*)(void*, uint64_t, _Bool))y0s_vt(self, 29))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_22_30(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, uint32_t))y0s_vt(self, 30))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_22_30(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, uint32_t))y0s_vt(self, 30))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_22_31(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*))y0s_vt(self, 31))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_22_31(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*))y0s_vt(self, 31))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_22_32(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, uint32_t))y0s_vt(self, 32))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_22_32(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, uint32_t))y0s_vt(self, 32))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_22_33(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*))y0s_vt(self, 33))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_22_33(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*))y0s_vt(self, 33))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_22_34(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    _Bool a1 = (uint8_t)ARG(c, 2) != 0;
    _Bool r = ((_Bool (*)(void*, uint64_t, _Bool))y0s_vt(self, 34))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_22_34(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    _Bool a1 = (uint8_t)ARG(c, 2) != 0;
    _Bool r = ((_Bool (*)(void*, uint64_t, _Bool))y0s_vt(self, 34))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_22_35(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*))y0s_vt(self, 35))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_22_35(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*))y0s_vt(self, 35))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_22_36(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, uint32_t))y0s_vt(self, 36))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_22_36(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, uint32_t))y0s_vt(self, 36))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_22_37(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, uint64_t, uint32_t, uint32_t))y0s_vt(self, 37))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sf_22_37(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, uint64_t, uint32_t, uint32_t))y0s_vt(self, 37))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sv_22_38(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, uint64_t, uint32_t, uint32_t))y0s_vt(self, 38))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sf_22_38(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, uint64_t, uint32_t, uint32_t))y0s_vt(self, 38))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sv_22_39(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*, void*))y0s_vt(self, 39))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sf_22_39(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*, void*))y0s_vt(self, 39))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sv_22_40(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    uint64_t r = ((uint64_t (*)(void*, uint64_t, uint32_t))y0s_vt(self, 40))(self, a0, a1);
    RET(c, (uint64_t)r);
}
static void sf_22_40(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    uint64_t r = ((uint64_t (*)(void*, uint64_t, uint32_t))y0s_vt(self, 40))(self, a0, a1);
    RET(c, (uint64_t)r);
}
static void sv_22_41(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    uint64_t r = ((uint64_t (*)(void*, uint32_t, int32_t))y0s_vt(self, 41))(self, a0, a1);
    RET(c, (uint64_t)r);
}
static void sf_22_41(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    uint64_t r = ((uint64_t (*)(void*, uint32_t, int32_t))y0s_vt(self, 41))(self, a0, a1);
    RET(c, (uint64_t)r);
}
static void sv_22_42(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    uint64_t r = ((uint64_t (*)(void*, uint32_t, uint64_t))y0s_vt(self, 42))(self, a0, a1);
    RET(c, (uint64_t)r);
}
static void sf_22_42(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    uint64_t r = ((uint64_t (*)(void*, uint32_t, uint64_t))y0s_vt(self, 42))(self, a0, a1);
    RET(c, (uint64_t)r);
}
static void sv_22_43(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*))y0s_vt(self, 43))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_22_43(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*))y0s_vt(self, 43))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_22_44(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*))y0s_vt(self, 44))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_22_44(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*))y0s_vt(self, 44))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_22_45(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*))y0s_vt(self, 45))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_22_45(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*))y0s_vt(self, 45))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_22_46(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*))y0s_vt(self, 46))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_22_46(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*))y0s_vt(self, 46))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_22_47(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, int32_t))y0s_vt(self, 47))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_22_47(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, int32_t))y0s_vt(self, 47))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_22_48(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t g1 = ARG(c, 2); uint32_t n1 = g1 ? 1 : 0; void* a1 = y0s_in(209, g1, n1);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*))y0s_vt(self, 48))(self, a0, a1);
    y0s_free(a1);
    RET(c, (uint8_t)r);
}
static void sf_22_48(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t g1 = ARG(c, 2); uint32_t n1 = g1 ? 1 : 0; void* a1 = y0s_in(209, g1, n1);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*))y0s_vt(self, 48))(self, a0, a1);
    y0s_free(a1);
    RET(c, (uint8_t)r);
}
static void sv_22_49(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*))y0s_vt(self, 49))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_22_49(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*))y0s_vt(self, 49))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_22_50(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*))y0s_vt(self, 50))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_22_50(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*))y0s_vt(self, 50))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_22_51(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    _Bool a1 = (uint8_t)ARG(c, 2) != 0;
    _Bool r = ((_Bool (*)(void*, uint64_t, _Bool))y0s_vt(self, 51))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_22_51(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    _Bool a1 = (uint8_t)ARG(c, 2) != 0;
    _Bool r = ((_Bool (*)(void*, uint64_t, _Bool))y0s_vt(self, 51))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_22_52(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, uint64_t))y0s_vt(self, 52))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_22_52(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, uint64_t))y0s_vt(self, 52))(self, a0);
    RET(c, (uint8_t)r);
}
static void sv_22_53(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*))y0s_vt(self, 53))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_22_53(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*))y0s_vt(self, 53))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_22_54(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*, void*))y0s_vt(self, 54))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sf_22_54(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*, void*))y0s_vt(self, 54))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sv_22_55(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*, int32_t))y0s_vt(self, 55))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sf_22_55(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*, int32_t))y0s_vt(self, 55))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sv_22_56(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*))y0s_vt(self, 56))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_22_56(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*))y0s_vt(self, 56))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_22_57(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, uint64_t, uint32_t, void*))y0s_vt(self, 57))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sf_22_57(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, uint64_t, uint32_t, void*))y0s_vt(self, 57))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sv_22_58(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, uint64_t, uint32_t, void*))y0s_vt(self, 58))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sf_22_58(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, uint64_t, uint32_t, void*))y0s_vt(self, 58))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sv_22_59(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, uint32_t))y0s_vt(self, 59))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_22_59(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, uint32_t))y0s_vt(self, 59))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_22_60(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, int32_t))y0s_vt(self, 60))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_22_60(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, int32_t))y0s_vt(self, 60))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_22_61(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, int32_t))y0s_vt(self, 61))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_22_61(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, int32_t))y0s_vt(self, 61))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_22_62(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    uint64_t r = ((uint64_t (*)(void*, uint64_t, void*))y0s_vt(self, 62))(self, a0, a1);
    RET(c, (uint64_t)r);
}
static void sf_22_62(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    uint64_t r = ((uint64_t (*)(void*, uint64_t, void*))y0s_vt(self, 62))(self, a0, a1);
    RET(c, (uint64_t)r);
}
static void sv_22_63(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    int32_t r = ((int32_t (*)(void*, uint64_t, void*, void*))y0s_vt(self, 63))(self, a0, a1, a2);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_22_63(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    int32_t r = ((int32_t (*)(void*, uint64_t, void*, void*))y0s_vt(self, 63))(self, a0, a1, a2);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_22_64(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    _Bool a1 = (uint8_t)ARG(c, 2) != 0;
    uint64_t r = ((uint64_t (*)(void*, uint64_t, _Bool))y0s_vt(self, 64))(self, a0, a1);
    RET(c, (uint64_t)r);
}
static void sf_22_64(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    _Bool a1 = (uint8_t)ARG(c, 2) != 0;
    uint64_t r = ((uint64_t (*)(void*, uint64_t, _Bool))y0s_vt(self, 64))(self, a0, a1);
    RET(c, (uint64_t)r);
}
static void sv_22_65(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, uint64_t))y0s_vt(self, 65))(self, a0);
    RET(c, (uint64_t)r);
}
static void sf_22_65(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, uint64_t))y0s_vt(self, 65))(self, a0);
    RET(c, (uint64_t)r);
}
static void sv_22_66(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    uint64_t r = ((uint64_t (*)(void*, uint32_t, uint64_t))y0s_vt(self, 66))(self, a0, a1);
    RET(c, (uint64_t)r);
}
static void sf_22_66(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    uint64_t r = ((uint64_t (*)(void*, uint32_t, uint64_t))y0s_vt(self, 66))(self, a0, a1);
    RET(c, (uint64_t)r);
}
static void sv_22_67(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    uint64_t r = ((uint64_t (*)(void*, uint32_t, uint64_t))y0s_vt(self, 67))(self, a0, a1);
    RET(c, (uint64_t)r);
}
static void sf_22_67(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    uint64_t r = ((uint64_t (*)(void*, uint32_t, uint64_t))y0s_vt(self, 67))(self, a0, a1);
    RET(c, (uint64_t)r);
}
static void sv_22_68(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, uint64_t))y0s_vt(self, 68))(self, a0);
    RET(c, (uint64_t)r);
}
static void sf_22_68(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, uint64_t))y0s_vt(self, 68))(self, a0);
    RET(c, (uint64_t)r);
}
static void sv_22_69(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, uint64_t))y0s_vt(self, 69))(self, a0);
    RET(c, (uint64_t)r);
}
static void sf_22_69(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, uint64_t))y0s_vt(self, 69))(self, a0);
    RET(c, (uint64_t)r);
}
static void sv_22_70(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t r = ((uint32_t (*)(void*))y0s_vt(self, 70))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_22_70(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t r = ((uint32_t (*)(void*))y0s_vt(self, 70))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_22_71(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    uint32_t r = ((uint32_t (*)(void*, void*, uint32_t))y0s_vt(self, 71))(self, a0, a1);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_22_71(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    uint32_t r = ((uint32_t (*)(void*, void*, uint32_t))y0s_vt(self, 71))(self, a0, a1);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_22_72(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint32_t r = ((uint32_t (*)(void*, uint64_t))y0s_vt(self, 72))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_22_72(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint32_t r = ((uint32_t (*)(void*, uint64_t))y0s_vt(self, 72))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_22_73(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    uint32_t a3 = (uint32_t)ARG(c, 4);
    void* a4 = (void*)ARG(c, 5);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*, void*, uint32_t, void*))y0s_vt(self, 73))(self, a0, a1, a2, a3, a4);
    RET(c, (uint8_t)r);
}
static void sf_22_73(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    uint32_t a3 = (uint32_t)ARG(c, 4);
    void* a4 = (void*)ARG(c, 5);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*, void*, uint32_t, void*))y0s_vt(self, 73))(self, a0, a1, a2, a3, a4);
    RET(c, (uint8_t)r);
}
static void sv_22_74(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*, void*))y0s_vt(self, 74))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sf_22_74(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*, void*))y0s_vt(self, 74))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sv_22_75(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    _Bool a1 = (uint8_t)ARG(c, 2) != 0;
    _Bool r = ((_Bool (*)(void*, uint64_t, _Bool))y0s_vt(self, 75))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_22_75(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    _Bool a1 = (uint8_t)ARG(c, 2) != 0;
    _Bool r = ((_Bool (*)(void*, uint64_t, _Bool))y0s_vt(self, 75))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_22_76(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint32_t, void*))y0s_vt(self, 76))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_22_76(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint32_t, void*))y0s_vt(self, 76))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_22_77(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool a0 = (uint8_t)ARG(c, 1) != 0;
    ((void (*)(void*, _Bool))y0s_vt(self, 77))(self, a0);
}
static void sf_22_77(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool a0 = (uint8_t)ARG(c, 1) != 0;
    ((void (*)(void*, _Bool))y0s_vt(self, 77))(self, a0);
}
static void sv_22_78(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    uint64_t r = ((uint64_t (*)(void*, void*, uint32_t))y0s_vt(self, 78))(self, a0, a1);
    RET(c, (uint64_t)r);
}
static void sf_22_78(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    uint64_t r = ((uint64_t (*)(void*, void*, uint32_t))y0s_vt(self, 78))(self, a0, a1);
    RET(c, (uint64_t)r);
}
static void sv_22_79(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    uint64_t r = ((uint64_t (*)(void*, void*, uint32_t))y0s_vt(self, 79))(self, a0, a1);
    RET(c, (uint64_t)r);
}
static void sf_22_79(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    uint64_t r = ((uint64_t (*)(void*, void*, uint32_t))y0s_vt(self, 79))(self, a0, a1);
    RET(c, (uint64_t)r);
}
static void sv_22_80(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t r = ((uint64_t (*)(void*))y0s_vt(self, 80))(self);
    RET(c, (uint64_t)r);
}
static void sf_22_80(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t r = ((uint64_t (*)(void*))y0s_vt(self, 80))(self);
    RET(c, (uint64_t)r);
}
static void sv_22_81(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    uint64_t r = ((uint64_t (*)(void*, uint64_t, uint64_t))y0s_vt(self, 81))(self, a0, a1);
    RET(c, (uint64_t)r);
}
static void sf_22_81(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    uint64_t r = ((uint64_t (*)(void*, uint64_t, uint64_t))y0s_vt(self, 81))(self, a0, a1);
    RET(c, (uint64_t)r);
}
static void sv_22_82(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    uint64_t r = ((uint64_t (*)(void*, uint64_t, uint64_t))y0s_vt(self, 82))(self, a0, a1);
    RET(c, (uint64_t)r);
}
static void sf_22_82(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    uint64_t r = ((uint64_t (*)(void*, uint64_t, uint64_t))y0s_vt(self, 82))(self, a0, a1);
    RET(c, (uint64_t)r);
}
static void sv_22_83(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    uint64_t r = ((uint64_t (*)(void*, uint64_t, uint32_t))y0s_vt(self, 83))(self, a0, a1);
    RET(c, (uint64_t)r);
}
static void sf_22_83(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    uint64_t r = ((uint64_t (*)(void*, uint64_t, uint32_t))y0s_vt(self, 83))(self, a0, a1);
    RET(c, (uint64_t)r);
}
static void sv_22_84(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    uint64_t r = ((uint64_t (*)(void*, uint64_t, uint32_t))y0s_vt(self, 84))(self, a0, a1);
    RET(c, (uint64_t)r);
}
static void sf_22_84(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    uint64_t r = ((uint64_t (*)(void*, uint64_t, uint32_t))y0s_vt(self, 84))(self, a0, a1);
    RET(c, (uint64_t)r);
}
static void sv_22_85(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, uint64_t))y0s_vt(self, 85))(self, a0);
    RET(c, (uint64_t)r);
}
static void sf_22_85(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, uint64_t))y0s_vt(self, 85))(self, a0);
    RET(c, (uint64_t)r);
}
static void sv_22_86(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, uint64_t))y0s_vt(self, 86))(self, a0);
    RET(c, (uint64_t)r);
}
static void sf_22_86(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, uint64_t))y0s_vt(self, 86))(self, a0);
    RET(c, (uint64_t)r);
}
static void sv_22_87(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 87))(self);
    RET(c, (uint8_t)r);
}
static void sf_22_87(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 87))(self);
    RET(c, (uint8_t)r);
}
static void sv_22_88(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t r = ((uint64_t (*)(void*))y0s_vt(self, 88))(self);
    RET(c, (uint64_t)r);
}
static void sf_22_88(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t r = ((uint64_t (*)(void*))y0s_vt(self, 88))(self);
    RET(c, (uint64_t)r);
}
static const y0_hostfn vt_22[] = { sv_22_0, sv_22_2, sv_22_1, sv_22_3, sv_22_4, sv_22_5, sv_22_6, sv_22_7, sv_22_8, sv_22_9, sv_22_10, sv_22_11, sv_22_12, sv_22_13, sv_22_14, sv_22_15, sv_22_17, sv_22_16, sv_22_18, sv_22_19, sv_22_20, sv_22_21, sv_22_22, sv_22_23, sv_22_24, sv_22_25, sv_22_26, sv_22_27, sv_22_28, sv_22_29, sv_22_30, sv_22_31, sv_22_32, sv_22_33, sv_22_34, sv_22_35, sv_22_36, sv_22_37, sv_22_38, sv_22_39, sv_22_40, sv_22_41, sv_22_42, sv_22_43, sv_22_44, sv_22_45, sv_22_46, sv_22_47, sv_22_48, sv_22_49, sv_22_50, sv_22_51, sv_22_52, sv_22_53, sv_22_54, sv_22_55, sv_22_56, sv_22_57, sv_22_58, sv_22_59, sv_22_60, sv_22_61, sv_22_62, sv_22_63, sv_22_64, sv_22_65, sv_22_66, sv_22_67, sv_22_68, sv_22_69, sv_22_70, sv_22_71, sv_22_72, sv_22_73, sv_22_74, sv_22_75, sv_22_76, sv_22_77, sv_22_78, sv_22_79, sv_22_80, sv_22_81, sv_22_82, sv_22_83, sv_22_84, sv_22_85, sv_22_86, sv_22_87, sv_22_88 };
static void sv_23_0(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t r = ((uint32_t (*)(void*))y0s_vt(self, 0))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_23_0(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t r = ((uint32_t (*)(void*))y0s_vt(self, 0))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_23_1(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    uint32_t r = ((uint32_t (*)(void*, void*, uint32_t))y0s_vt(self, 1))(self, a0, a1);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_23_1(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    uint32_t r = ((uint32_t (*)(void*, void*, uint32_t))y0s_vt(self, 1))(self, a0, a1);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_23_2(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    int32_t r = ((int32_t (*)(void*, uint32_t, void*, int32_t))y0s_vt(self, 2))(self, a0, a1, a2);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_23_2(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    int32_t r = ((int32_t (*)(void*, uint32_t, void*, int32_t))y0s_vt(self, 2))(self, a0, a1, a2);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_23_3(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    int32_t r = ((int32_t (*)(void*, uint32_t, void*, int32_t))y0s_vt(self, 3))(self, a0, a1, a2);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_23_3(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    int32_t r = ((int32_t (*)(void*, uint32_t, void*, int32_t))y0s_vt(self, 3))(self, a0, a1, a2);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_23_4(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, uint32_t))y0s_vt(self, 4))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_23_4(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, uint32_t))y0s_vt(self, 4))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static const y0_hostfn vt_23[] = { sv_23_0, sv_23_1, sv_23_2, sv_23_3, sv_23_4 };
static void sv_24_dtor(y0_ctx* c) { y0s_warn("guest destroyed ISteamHTMLSurface interface object, ignored"); RET(c, c->rcx); }
static void sv_24_2(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 2))(self);
    RET(c, (uint8_t)r);
}
static void sf_24_2(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 2))(self);
    RET(c, (uint8_t)r);
}
static void sv_24_3(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 3))(self);
    RET(c, (uint8_t)r);
}
static void sf_24_3(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 3))(self);
    RET(c, (uint8_t)r);
}
static void sv_24_4(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    uint64_t r = ((uint64_t (*)(void*, void*, void*))y0s_vt(self, 4))(self, a0, a1);
    RET(c, (uint64_t)r);
}
static void sf_24_4(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    uint64_t r = ((uint64_t (*)(void*, void*, void*))y0s_vt(self, 4))(self, a0, a1);
    RET(c, (uint64_t)r);
}
static void sv_24_5(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    ((void (*)(void*, uint32_t))y0s_vt(self, 5))(self, a0);
}
static void sf_24_5(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    ((void (*)(void*, uint32_t))y0s_vt(self, 5))(self, a0);
}
static void sv_24_6(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    ((void (*)(void*, uint32_t, void*, void*))y0s_vt(self, 6))(self, a0, a1, a2);
}
static void sf_24_6(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    ((void (*)(void*, uint32_t, void*, void*))y0s_vt(self, 6))(self, a0, a1, a2);
}
static void sv_24_7(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    ((void (*)(void*, uint32_t, uint32_t, uint32_t))y0s_vt(self, 7))(self, a0, a1, a2);
}
static void sf_24_7(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    ((void (*)(void*, uint32_t, uint32_t, uint32_t))y0s_vt(self, 7))(self, a0, a1, a2);
}
static void sv_24_8(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    ((void (*)(void*, uint32_t))y0s_vt(self, 8))(self, a0);
}
static void sf_24_8(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    ((void (*)(void*, uint32_t))y0s_vt(self, 8))(self, a0);
}
static void sv_24_9(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    ((void (*)(void*, uint32_t))y0s_vt(self, 9))(self, a0);
}
static void sf_24_9(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    ((void (*)(void*, uint32_t))y0s_vt(self, 9))(self, a0);
}
static void sv_24_10(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    ((void (*)(void*, uint32_t))y0s_vt(self, 10))(self, a0);
}
static void sf_24_10(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    ((void (*)(void*, uint32_t))y0s_vt(self, 10))(self, a0);
}
static void sv_24_11(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    ((void (*)(void*, uint32_t))y0s_vt(self, 11))(self, a0);
}
static void sf_24_11(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    ((void (*)(void*, uint32_t))y0s_vt(self, 11))(self, a0);
}
static void sv_24_12(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    ((void (*)(void*, uint32_t, void*, void*))y0s_vt(self, 12))(self, a0, a1, a2);
}
static void sf_24_12(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    ((void (*)(void*, uint32_t, void*, void*))y0s_vt(self, 12))(self, a0, a1, a2);
}
static void sv_24_13(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    ((void (*)(void*, uint32_t, void*))y0s_vt(self, 13))(self, a0, a1);
}
static void sf_24_13(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    ((void (*)(void*, uint32_t, void*))y0s_vt(self, 13))(self, a0, a1);
}
static void sv_24_14(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    ((void (*)(void*, uint32_t, int32_t))y0s_vt(self, 14))(self, a0, a1);
}
static void sf_24_14(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    ((void (*)(void*, uint32_t, int32_t))y0s_vt(self, 14))(self, a0, a1);
}
static void sv_24_15(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    ((void (*)(void*, uint32_t, int32_t))y0s_vt(self, 15))(self, a0, a1);
}
static void sf_24_15(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    ((void (*)(void*, uint32_t, int32_t))y0s_vt(self, 15))(self, a0, a1);
}
static void sv_24_16(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    ((void (*)(void*, uint32_t, int32_t))y0s_vt(self, 16))(self, a0, a1);
}
static void sf_24_16(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    ((void (*)(void*, uint32_t, int32_t))y0s_vt(self, 16))(self, a0, a1);
}
static void sv_24_17(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    ((void (*)(void*, uint32_t, int32_t, int32_t))y0s_vt(self, 17))(self, a0, a1, a2);
}
static void sf_24_17(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    ((void (*)(void*, uint32_t, int32_t, int32_t))y0s_vt(self, 17))(self, a0, a1, a2);
}
static void sv_24_18(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    ((void (*)(void*, uint32_t, int32_t))y0s_vt(self, 18))(self, a0, a1);
}
static void sf_24_18(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    ((void (*)(void*, uint32_t, int32_t))y0s_vt(self, 18))(self, a0, a1);
}
static void sv_24_19(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    _Bool a3 = (uint8_t)ARG(c, 4) != 0;
    ((void (*)(void*, uint32_t, uint32_t, int32_t, _Bool))y0s_vt(self, 19))(self, a0, a1, a2, a3);
}
static void sf_24_19(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    _Bool a3 = (uint8_t)ARG(c, 4) != 0;
    ((void (*)(void*, uint32_t, uint32_t, int32_t, _Bool))y0s_vt(self, 19))(self, a0, a1, a2, a3);
}
static void sv_24_20(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    ((void (*)(void*, uint32_t, uint32_t, int32_t))y0s_vt(self, 20))(self, a0, a1, a2);
}
static void sf_24_20(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    ((void (*)(void*, uint32_t, uint32_t, int32_t))y0s_vt(self, 20))(self, a0, a1, a2);
}
static void sv_24_21(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    ((void (*)(void*, uint32_t, uint32_t, int32_t))y0s_vt(self, 21))(self, a0, a1, a2);
}
static void sf_24_21(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    ((void (*)(void*, uint32_t, uint32_t, int32_t))y0s_vt(self, 21))(self, a0, a1, a2);
}
static void sv_24_22(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    ((void (*)(void*, uint32_t, uint32_t))y0s_vt(self, 22))(self, a0, a1);
}
static void sf_24_22(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    ((void (*)(void*, uint32_t, uint32_t))y0s_vt(self, 22))(self, a0, a1);
}
static void sv_24_23(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    ((void (*)(void*, uint32_t, uint32_t))y0s_vt(self, 23))(self, a0, a1);
}
static void sf_24_23(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    ((void (*)(void*, uint32_t, uint32_t))y0s_vt(self, 23))(self, a0, a1);
}
static void sv_24_24(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    _Bool a1 = (uint8_t)ARG(c, 2) != 0;
    ((void (*)(void*, uint32_t, _Bool))y0s_vt(self, 24))(self, a0, a1);
}
static void sf_24_24(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    _Bool a1 = (uint8_t)ARG(c, 2) != 0;
    ((void (*)(void*, uint32_t, _Bool))y0s_vt(self, 24))(self, a0, a1);
}
static void sv_24_25(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    ((void (*)(void*, uint32_t))y0s_vt(self, 25))(self, a0);
}
static void sf_24_25(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    ((void (*)(void*, uint32_t))y0s_vt(self, 25))(self, a0);
}
static void sv_24_26(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    ((void (*)(void*, uint32_t))y0s_vt(self, 26))(self, a0);
}
static void sf_24_26(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    ((void (*)(void*, uint32_t))y0s_vt(self, 26))(self, a0);
}
static void sv_24_27(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    ((void (*)(void*, uint32_t))y0s_vt(self, 27))(self, a0);
}
static void sf_24_27(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    ((void (*)(void*, uint32_t))y0s_vt(self, 27))(self, a0);
}
static void sv_24_28(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool a2 = (uint8_t)ARG(c, 3) != 0;
    _Bool a3 = (uint8_t)ARG(c, 4) != 0;
    ((void (*)(void*, uint32_t, void*, _Bool, _Bool))y0s_vt(self, 28))(self, a0, a1, a2, a3);
}
static void sf_24_28(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool a2 = (uint8_t)ARG(c, 3) != 0;
    _Bool a3 = (uint8_t)ARG(c, 4) != 0;
    ((void (*)(void*, uint32_t, void*, _Bool, _Bool))y0s_vt(self, 28))(self, a0, a1, a2, a3);
}
static void sv_24_29(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    ((void (*)(void*, uint32_t))y0s_vt(self, 29))(self, a0);
}
static void sf_24_29(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    ((void (*)(void*, uint32_t))y0s_vt(self, 29))(self, a0);
}
static void sv_24_30(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    ((void (*)(void*, uint32_t, int32_t, int32_t))y0s_vt(self, 30))(self, a0, a1, a2);
}
static void sf_24_30(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    ((void (*)(void*, uint32_t, int32_t, int32_t))y0s_vt(self, 30))(self, a0, a1, a2);
}
static void sv_24_31(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    uint32_t a4 = (uint32_t)ARG(c, 5);
    _Bool a5 = (uint8_t)ARG(c, 6) != 0;
    _Bool a6 = (uint8_t)ARG(c, 7) != 0;
    ((void (*)(void*, void*, void*, void*, void*, uint32_t, _Bool, _Bool))y0s_vt(self, 31))(self, a0, a1, a2, a3, a4, a5, a6);
}
static void sf_24_31(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    uint32_t a4 = (uint32_t)ARG(c, 5);
    _Bool a5 = (uint8_t)ARG(c, 6) != 0;
    _Bool a6 = (uint8_t)ARG(c, 7) != 0;
    ((void (*)(void*, void*, void*, void*, void*, uint32_t, _Bool, _Bool))y0s_vt(self, 31))(self, a0, a1, a2, a3, a4, a5, a6);
}
static void sv_24_32(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    float a1; memcpy(&a1, &c->xmm[2].f[0], sizeof a1);
    int32_t a2 = (int32_t)ARG(c, 3);
    int32_t a3 = (int32_t)ARG(c, 4);
    ((void (*)(void*, uint32_t, float, int32_t, int32_t))y0s_vt(self, 32))(self, a0, a1, a2, a3);
}
static void sf_24_32(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    float a1; memcpy(&a1, &c->xmm[2].f[0], sizeof a1);
    int32_t a2 = (int32_t)ARG(c, 3);
    int32_t a3 = (int32_t)ARG(c, 4);
    ((void (*)(void*, uint32_t, float, int32_t, int32_t))y0s_vt(self, 32))(self, a0, a1, a2, a3);
}
static void sv_24_33(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    _Bool a1 = (uint8_t)ARG(c, 2) != 0;
    ((void (*)(void*, uint32_t, _Bool))y0s_vt(self, 33))(self, a0, a1);
}
static void sf_24_33(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    _Bool a1 = (uint8_t)ARG(c, 2) != 0;
    ((void (*)(void*, uint32_t, _Bool))y0s_vt(self, 33))(self, a0, a1);
}
static void sv_24_34(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    float a1; memcpy(&a1, &c->xmm[2].f[0], sizeof a1);
    ((void (*)(void*, uint32_t, float))y0s_vt(self, 34))(self, a0, a1);
}
static void sf_24_34(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    float a1; memcpy(&a1, &c->xmm[2].f[0], sizeof a1);
    ((void (*)(void*, uint32_t, float))y0s_vt(self, 34))(self, a0, a1);
}
static void sv_24_35(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    ((void (*)(void*, uint32_t))y0s_vt(self, 35))(self, a0);
}
static void sf_24_35(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    ((void (*)(void*, uint32_t))y0s_vt(self, 35))(self, a0);
}
static void sv_24_36(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    _Bool a1 = (uint8_t)ARG(c, 2) != 0;
    ((void (*)(void*, uint32_t, _Bool))y0s_vt(self, 36))(self, a0, a1);
}
static void sf_24_36(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    _Bool a1 = (uint8_t)ARG(c, 2) != 0;
    ((void (*)(void*, uint32_t, _Bool))y0s_vt(self, 36))(self, a0, a1);
}
static void sv_24_37(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    _Bool a1 = (uint8_t)ARG(c, 2) != 0;
    ((void (*)(void*, uint32_t, _Bool))y0s_vt(self, 37))(self, a0, a1);
}
static void sf_24_37(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    _Bool a1 = (uint8_t)ARG(c, 2) != 0;
    ((void (*)(void*, uint32_t, _Bool))y0s_vt(self, 37))(self, a0, a1);
}
static void sv_24_38(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    ((void (*)(void*, uint32_t, void*))y0s_vt(self, 38))(self, a0, a1);
}
static void sf_24_38(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    ((void (*)(void*, uint32_t, void*))y0s_vt(self, 38))(self, a0, a1);
}
static const y0_hostfn vt_24[] = { sv_24_dtor, sv_24_2, sv_24_3, sv_24_4, sv_24_5, sv_24_6, sv_24_7, sv_24_8, sv_24_9, sv_24_10, sv_24_11, sv_24_12, sv_24_13, sv_24_14, sv_24_15, sv_24_16, sv_24_17, sv_24_18, sv_24_19, sv_24_20, sv_24_21, sv_24_22, sv_24_23, sv_24_24, sv_24_25, sv_24_26, sv_24_27, sv_24_28, sv_24_29, sv_24_30, sv_24_31, sv_24_32, sv_24_33, sv_24_34, sv_24_35, sv_24_36, sv_24_37, sv_24_38 };
static void sv_25_0(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, int32_t))y0s_vt(self, 0))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_25_0(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, int32_t))y0s_vt(self, 0))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_25_1(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, int32_t, void*, void*))y0s_vt(self, 1))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sf_25_1(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, int32_t, void*, void*))y0s_vt(self, 1))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sv_25_2(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    void* a4 = (void*)ARG(c, 5);
    _Bool r = ((_Bool (*)(void*, int32_t, uint32_t, void*, void*, void*))y0s_vt(self, 2))(self, a0, a1, a2, a3, a4);
    RET(c, (uint8_t)r);
}
static void sf_25_2(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    void* a4 = (void*)ARG(c, 5);
    _Bool r = ((_Bool (*)(void*, int32_t, uint32_t, void*, void*, void*))y0s_vt(self, 2))(self, a0, a1, a2, a3, a4);
    RET(c, (uint8_t)r);
}
static void sv_25_3(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    uint32_t r = ((uint32_t (*)(void*, int32_t))y0s_vt(self, 3))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_25_3(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    uint32_t r = ((uint32_t (*)(void*, int32_t))y0s_vt(self, 3))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_25_4(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, int32_t, uint64_t))y0s_vt(self, 4))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_25_4(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, int32_t, uint64_t))y0s_vt(self, 4))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_25_5(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    ((void (*)(void*, int32_t))y0s_vt(self, 5))(self, a0);
}
static void sf_25_5(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    ((void (*)(void*, int32_t))y0s_vt(self, 5))(self, a0);
}
static void sv_25_6(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, void*))y0s_vt(self, 6))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_25_6(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, void*))y0s_vt(self, 6))(self, a0);
    RET(c, (uint8_t)r);
}
static void sv_25_7(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, void*, void*, uint32_t))y0s_vt(self, 7))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sf_25_7(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, void*, void*, uint32_t))y0s_vt(self, 7))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sv_25_8(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, int32_t, void*, void*))y0s_vt(self, 8))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sf_25_8(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, int32_t, void*, void*))y0s_vt(self, 8))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sv_25_9(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    _Bool a3 = (uint8_t)ARG(c, 4) != 0;
    _Bool r = ((_Bool (*)(void*, void*, void*, uint32_t, _Bool))y0s_vt(self, 9))(self, a0, a1, a2, a3);
    RET(c, (uint8_t)r);
}
static void sf_25_9(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    _Bool a3 = (uint8_t)ARG(c, 4) != 0;
    _Bool r = ((_Bool (*)(void*, void*, void*, uint32_t, _Bool))y0s_vt(self, 9))(self, a0, a1, a2, a3);
    RET(c, (uint8_t)r);
}
static void sv_25_10(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    uint32_t a3 = (uint32_t)ARG(c, 4);
    _Bool r = ((_Bool (*)(void*, void*, void*, void*, uint32_t))y0s_vt(self, 10))(self, a0, a1, a2, a3);
    RET(c, (uint8_t)r);
}
static void sf_25_10(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    uint32_t a3 = (uint32_t)ARG(c, 4);
    _Bool r = ((_Bool (*)(void*, void*, void*, void*, uint32_t))y0s_vt(self, 10))(self, a0, a1, a2, a3);
    RET(c, (uint8_t)r);
}
static void sv_25_11(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, void*))y0s_vt(self, 11))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_25_11(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, void*))y0s_vt(self, 11))(self, a0);
    RET(c, (uint8_t)r);
}
static void sv_25_12(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, void*, int32_t))y0s_vt(self, 12))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_25_12(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, void*, int32_t))y0s_vt(self, 12))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_25_13(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, void*, void*, uint32_t))y0s_vt(self, 13))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sf_25_13(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, void*, void*, uint32_t))y0s_vt(self, 13))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sv_25_14(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, void*, uint64_t, uint32_t))y0s_vt(self, 14))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sf_25_14(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, void*, uint64_t, uint32_t))y0s_vt(self, 14))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sv_25_15(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    uint32_t a3 = (uint32_t)ARG(c, 4);
    void* a4 = (void*)ARG(c, 5);
    void* a5 = (void*)ARG(c, 6);
    uint32_t a6 = (uint32_t)ARG(c, 7);
    _Bool r = ((_Bool (*)(void*, void*, void*, void*, uint32_t, void*, void*, uint32_t))y0s_vt(self, 15))(self, a0, a1, a2, a3, a4, a5, a6);
    RET(c, (uint8_t)r);
}
static void sf_25_15(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    uint32_t a3 = (uint32_t)ARG(c, 4);
    void* a4 = (void*)ARG(c, 5);
    void* a5 = (void*)ARG(c, 6);
    uint32_t a6 = (uint32_t)ARG(c, 7);
    _Bool r = ((_Bool (*)(void*, void*, void*, void*, uint32_t, void*, void*, uint32_t))y0s_vt(self, 15))(self, a0, a1, a2, a3, a4, a5, a6);
    RET(c, (uint8_t)r);
}
static void sv_25_16(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    uint64_t a3 = (uint64_t)ARG(c, 4);
    _Bool r = ((_Bool (*)(void*, void*, uint64_t, uint32_t, uint64_t))y0s_vt(self, 16))(self, a0, a1, a2, a3);
    RET(c, (uint8_t)r);
}
static void sf_25_16(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    uint64_t a3 = (uint64_t)ARG(c, 4);
    _Bool r = ((_Bool (*)(void*, void*, uint64_t, uint32_t, uint64_t))y0s_vt(self, 16))(self, a0, a1, a2, a3);
    RET(c, (uint8_t)r);
}
static void sv_25_17(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    ((void (*)(void*))y0s_vt(self, 17))(self);
}
static void sf_25_17(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    ((void (*)(void*))y0s_vt(self, 17))(self);
}
static void sv_25_18(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, void*, int32_t))y0s_vt(self, 18))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_25_18(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, void*, int32_t))y0s_vt(self, 18))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_25_19(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    uint32_t a4 = (uint32_t)ARG(c, 5);
    void* a5 = (void*)ARG(c, 6);
    void* a6 = (void*)ARG(c, 7);
    uint32_t a7 = (uint32_t)ARG(c, 8);
    _Bool r = ((_Bool (*)(void*, void*, uint64_t, void*, void*, uint32_t, void*, void*, uint32_t))y0s_vt(self, 19))(self, a0, a1, a2, a3, a4, a5, a6, a7);
    RET(c, (uint8_t)r);
}
static void sf_25_19(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    uint32_t a4 = (uint32_t)ARG(c, 5);
    void* a5 = (void*)ARG(c, 6);
    void* a6 = (void*)ARG(c, 7);
    uint32_t a7 = (uint32_t)ARG(c, 8);
    _Bool r = ((_Bool (*)(void*, void*, uint64_t, void*, void*, uint32_t, void*, void*, uint32_t))y0s_vt(self, 19))(self, a0, a1, a2, a3, a4, a5, a6, a7);
    RET(c, (uint8_t)r);
}
static void sv_25_20(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 20))(self);
    RET(c, (uint8_t)r);
}
static void sf_25_20(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 20))(self);
    RET(c, (uint8_t)r);
}
static void sv_25_21(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, void*, void*))y0s_vt(self, 21))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_25_21(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, void*, void*))y0s_vt(self, 21))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_25_22(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    _Bool r = ((_Bool (*)(void*, int32_t, void*, void*, void*))y0s_vt(self, 22))(self, a0, a1, a2, a3);
    RET(c, (uint8_t)r);
}
static void sf_25_22(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    _Bool r = ((_Bool (*)(void*, int32_t, void*, void*, void*))y0s_vt(self, 22))(self, a0, a1, a2, a3);
    RET(c, (uint8_t)r);
}
static void sv_25_23(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, uint64_t))y0s_vt(self, 23))(self, a0);
    RET(c, (uint64_t)r);
}
static void sf_25_23(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, uint64_t))y0s_vt(self, 23))(self, a0);
    RET(c, (uint64_t)r);
}
static void sv_25_24(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*, void*))y0s_vt(self, 24))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sf_25_24(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*, void*))y0s_vt(self, 24))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sv_25_25(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    uint64_t r = ((uint64_t (*)(void*, void*, void*, uint32_t))y0s_vt(self, 25))(self, a0, a1, a2);
    RET(c, (uint64_t)r);
}
static void sf_25_25(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    uint64_t r = ((uint64_t (*)(void*, void*, void*, uint32_t))y0s_vt(self, 25))(self, a0, a1, a2);
    RET(c, (uint64_t)r);
}
static void sv_25_26(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t r = ((uint64_t (*)(void*))y0s_vt(self, 26))(self);
    RET(c, (uint64_t)r);
}
static void sf_25_26(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t r = ((uint64_t (*)(void*))y0s_vt(self, 26))(self);
    RET(c, (uint64_t)r);
}
static void sv_25_27(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t r = ((uint32_t (*)(void*))y0s_vt(self, 27))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_25_27(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t r = ((uint32_t (*)(void*))y0s_vt(self, 27))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_25_28(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    uint32_t a3 = (uint32_t)ARG(c, 4);
    _Bool r = ((_Bool (*)(void*, void*, void*, void*, uint32_t))y0s_vt(self, 28))(self, a0, a1, a2, a3);
    RET(c, (uint8_t)r);
}
static void sf_25_28(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    uint32_t a3 = (uint32_t)ARG(c, 4);
    _Bool r = ((_Bool (*)(void*, void*, void*, void*, uint32_t))y0s_vt(self, 28))(self, a0, a1, a2, a3);
    RET(c, (uint8_t)r);
}
static void sv_25_29(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, int32_t, void*, void*))y0s_vt(self, 29))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sf_25_29(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, int32_t, void*, void*))y0s_vt(self, 29))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sv_25_30(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t r = ((uint64_t (*)(void*))y0s_vt(self, 30))(self);
    RET(c, (uint64_t)r);
}
static void sf_25_30(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t r = ((uint64_t (*)(void*))y0s_vt(self, 30))(self);
    RET(c, (uint64_t)r);
}
static void sv_25_31(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, uint64_t, uint64_t, void*))y0s_vt(self, 31))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sf_25_31(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, uint64_t, uint64_t, void*))y0s_vt(self, 31))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sv_25_32(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    _Bool r = ((_Bool (*)(void*, uint64_t, uint64_t, void*, void*))y0s_vt(self, 32))(self, a0, a1, a2, a3);
    RET(c, (uint8_t)r);
}
static void sf_25_32(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    _Bool r = ((_Bool (*)(void*, uint64_t, uint64_t, void*, void*))y0s_vt(self, 32))(self, a0, a1, a2, a3);
    RET(c, (uint8_t)r);
}
static void sv_25_33(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool a3 = (uint8_t)ARG(c, 4) != 0;
    _Bool r = ((_Bool (*)(void*, uint64_t, uint64_t, void*, _Bool))y0s_vt(self, 33))(self, a0, a1, a2, a3);
    RET(c, (uint8_t)r);
}
static void sf_25_33(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool a3 = (uint8_t)ARG(c, 4) != 0;
    _Bool r = ((_Bool (*)(void*, uint64_t, uint64_t, void*, _Bool))y0s_vt(self, 33))(self, a0, a1, a2, a3);
    RET(c, (uint8_t)r);
}
static void sv_25_34(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    int64_t a3 = (int64_t)ARG(c, 4);
    _Bool r = ((_Bool (*)(void*, uint64_t, uint64_t, void*, int64_t))y0s_vt(self, 34))(self, a0, a1, a2, a3);
    RET(c, (uint8_t)r);
}
static void sf_25_34(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    int64_t a3 = (int64_t)ARG(c, 4);
    _Bool r = ((_Bool (*)(void*, uint64_t, uint64_t, void*, int64_t))y0s_vt(self, 34))(self, a0, a1, a2, a3);
    RET(c, (uint8_t)r);
}
static void sv_25_35(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    float a3; memcpy(&a3, (void*)(c->rsp + 40), sizeof a3);
    _Bool r = ((_Bool (*)(void*, uint64_t, uint64_t, void*, float))y0s_vt(self, 35))(self, a0, a1, a2, a3);
    RET(c, (uint8_t)r);
}
static void sf_25_35(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    float a3; memcpy(&a3, (void*)(c->rsp + 40), sizeof a3);
    _Bool r = ((_Bool (*)(void*, uint64_t, uint64_t, void*, float))y0s_vt(self, 35))(self, a0, a1, a2, a3);
    RET(c, (uint8_t)r);
}
static void sv_25_36(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*))y0s_vt(self, 36))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_25_36(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*))y0s_vt(self, 36))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_25_37(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, void*, void*))y0s_vt(self, 37))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_25_37(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, void*, void*))y0s_vt(self, 37))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static const y0_hostfn vt_25[] = { sv_25_0, sv_25_1, sv_25_2, sv_25_3, sv_25_4, sv_25_5, sv_25_6, sv_25_7, sv_25_8, sv_25_9, sv_25_10, sv_25_11, sv_25_12, sv_25_13, sv_25_14, sv_25_15, sv_25_16, sv_25_17, sv_25_18, sv_25_19, sv_25_20, sv_25_21, sv_25_22, sv_25_23, sv_25_24, sv_25_25, sv_25_26, sv_25_27, sv_25_28, sv_25_29, sv_25_30, sv_25_31, sv_25_35, sv_25_34, sv_25_33, sv_25_32, sv_25_36, sv_25_37 };
static void sv_26_0(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    ((void (*)(void*, uint32_t))y0s_vt(self, 0))(self, a0);
}
static void sf_26_0(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    ((void (*)(void*, uint32_t))y0s_vt(self, 0))(self, a0);
}
static void sv_26_1(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, void*))y0s_vt(self, 1))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_26_1(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, void*))y0s_vt(self, 1))(self, a0);
    RET(c, (uint8_t)r);
}
static void sv_26_2(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    ((void (*)(void*, uint32_t))y0s_vt(self, 2))(self, a0);
}
static void sf_26_2(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    ((void (*)(void*, uint32_t))y0s_vt(self, 2))(self, a0);
}
static void sv_26_3(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, uint32_t, void*, void*))y0s_vt(self, 3))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sf_26_3(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, uint32_t, void*, void*))y0s_vt(self, 3))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static const y0_hostfn vt_26[] = { sv_26_0, sv_26_1, sv_26_2, sv_26_3 };
static void sv_27_0(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 0))(self);
    RET(c, (uint8_t)r);
}
static void sf_27_0(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 0))(self);
    RET(c, (uint8_t)r);
}
static void sv_27_1(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 1))(self);
    RET(c, (uint8_t)r);
}
static void sf_27_1(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 1))(self);
    RET(c, (uint8_t)r);
}
static void sv_27_2(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, uint32_t))y0s_vt(self, 2))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_27_2(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, uint32_t))y0s_vt(self, 2))(self, a0);
    RET(c, (uint8_t)r);
}
static void sv_27_3(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, uint32_t))y0s_vt(self, 3))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_27_3(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, uint32_t))y0s_vt(self, 3))(self, a0);
    RET(c, (uint8_t)r);
}
static void sv_27_4(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, int32_t))y0s_vt(self, 4))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_27_4(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, int32_t))y0s_vt(self, 4))(self, a0);
    RET(c, (uint8_t)r);
}
static void sv_27_5(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, int32_t))y0s_vt(self, 5))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_27_5(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, int32_t))y0s_vt(self, 5))(self, a0);
    RET(c, (uint8_t)r);
}
static const y0_hostfn vt_27[] = { sv_27_0, sv_27_1, sv_27_2, sv_27_3, sv_27_4, sv_27_5 };
static void sv_28_0(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t r = ((uint32_t (*)(void*))y0s_vt(self, 0))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_28_0(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t r = ((uint32_t (*)(void*))y0s_vt(self, 0))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_28_1(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    uint32_t r = ((uint32_t (*)(void*, int32_t))y0s_vt(self, 1))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_28_1(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    uint32_t r = ((uint32_t (*)(void*, int32_t))y0s_vt(self, 1))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_28_2(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t ret = ARG(c, 1);
    uint32_t a0 = (uint32_t)ARG(c, 2);
    uint64_t r = ((uint64_t (*)(void*, uint32_t))y0s_vt(self, 2))(self, a0);
    memcpy((void*)ret, &r, 8);
    RET(c, ret);
}
static void sf_28_2(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, uint32_t))y0s_vt(self, 2))(self, a0);
    RET(c, r);
}
static void sv_28_3(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* r = ((void* (*)(void*, uint32_t))y0s_vt(self, 3))(self, a0);
    RET(c, (uint64_t)r);
}
static void sf_28_3(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* r = ((void* (*)(void*, uint32_t))y0s_vt(self, 3))(self, a0);
    RET(c, (uint64_t)r);
}
static void sv_28_4(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, uint32_t))y0s_vt(self, 4))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_28_4(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, uint32_t))y0s_vt(self, 4))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_28_5(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, uint32_t, void*, void*))y0s_vt(self, 5))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sf_28_5(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, uint32_t, void*, void*))y0s_vt(self, 5))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sv_28_6(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, uint64_t))y0s_vt(self, 6))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_28_6(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, uint64_t))y0s_vt(self, 6))(self, a0);
    RET(c, (uint8_t)r);
}
static const y0_hostfn vt_28[] = { sv_28_0, sv_28_1, sv_28_2, sv_28_3, sv_28_4, sv_28_5, sv_28_6 };
static void sv_29_0(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    int32_t a3 = (int32_t)ARG(c, 4);
    int32_t a4 = (int32_t)ARG(c, 5);
    int32_t r = ((int32_t (*)(void*, void*, void*, uint32_t, int32_t, int32_t))y0s_vt(self, 0))(self, a0, a1, a2, a3, a4);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_29_0(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    int32_t a3 = (int32_t)ARG(c, 4);
    int32_t a4 = (int32_t)ARG(c, 5);
    int32_t r = ((int32_t (*)(void*, void*, void*, uint32_t, int32_t, int32_t))y0s_vt(self, 0))(self, a0, a1, a2, a3, a4);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_29_1(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    int32_t r = ((int32_t (*)(void*, int32_t, void*, int32_t))y0s_vt(self, 1))(self, a0, a1, a2);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_29_1(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    int32_t r = ((int32_t (*)(void*, int32_t, void*, int32_t))y0s_vt(self, 1))(self, a0, a1, a2);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_29_2(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, void*))y0s_vt(self, 2))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_29_2(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, void*))y0s_vt(self, 2))(self, a0);
    RET(c, (uint8_t)r);
}
static void sv_29_3(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, void*))y0s_vt(self, 3))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_29_3(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, void*))y0s_vt(self, 3))(self, a0);
    RET(c, (uint8_t)r);
}
static void sv_29_4(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, void*, int32_t))y0s_vt(self, 4))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_29_4(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, void*, int32_t))y0s_vt(self, 4))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_29_5(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    int32_t r = ((int32_t (*)(void*, void*, void*, void*))y0s_vt(self, 5))(self, a0, a1, a2);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_29_5(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    int32_t r = ((int32_t (*)(void*, void*, void*, void*))y0s_vt(self, 5))(self, a0, a1, a2);
    RET(c, (uint64_t)(uint32_t)r);
}
static const y0_hostfn vt_29[] = { sv_29_0, sv_29_1, sv_29_2, sv_29_3, sv_29_4, sv_29_5 };
static void sv_30_0(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    uint32_t r = ((uint32_t (*)(void*, void*, int32_t, void*))y0s_vt(self, 0))(self, a0, a1, a2);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_30_0(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    uint32_t r = ((uint32_t (*)(void*, void*, int32_t, void*))y0s_vt(self, 0))(self, a0, a1, a2);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_30_1(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    uint32_t r = ((uint32_t (*)(void*, void*, int32_t, void*))y0s_vt(self, 1))(self, a0, a1, a2);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_30_1(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    uint32_t r = ((uint32_t (*)(void*, void*, int32_t, void*))y0s_vt(self, 1))(self, a0, a1, a2);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_30_2(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    uint32_t r = ((uint32_t (*)(void*, int32_t, int32_t, void*))y0s_vt(self, 2))(self, a0, a1, a2);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_30_2(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    uint32_t r = ((uint32_t (*)(void*, int32_t, int32_t, void*))y0s_vt(self, 2))(self, a0, a1, a2);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_30_3(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    uint32_t r = ((uint32_t (*)(void*, void*, int32_t, int32_t, void*))y0s_vt(self, 3))(self, a0, a1, a2, a3);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_30_3(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    uint32_t r = ((uint32_t (*)(void*, void*, int32_t, int32_t, void*))y0s_vt(self, 3))(self, a0, a1, a2, a3);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_30_4(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, uint32_t))y0s_vt(self, 4))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_30_4(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, uint32_t))y0s_vt(self, 4))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_30_5(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool a3 = (uint8_t)ARG(c, 4) != 0;
    _Bool r = ((_Bool (*)(void*, uint32_t, int32_t, void*, _Bool))y0s_vt(self, 5))(self, a0, a1, a2, a3);
    RET(c, (uint8_t)r);
}
static void sf_30_5(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool a3 = (uint8_t)ARG(c, 4) != 0;
    _Bool r = ((_Bool (*)(void*, uint32_t, int32_t, void*, _Bool))y0s_vt(self, 5))(self, a0, a1, a2, a3);
    RET(c, (uint8_t)r);
}
static void sv_30_6(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, uint32_t))y0s_vt(self, 6))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_30_6(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, uint32_t))y0s_vt(self, 6))(self, a0);
    RET(c, (uint8_t)r);
}
static void sv_30_7(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    int64_t a1 = (int64_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint32_t, int64_t))y0s_vt(self, 7))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_30_7(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    int64_t a1 = (int64_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint32_t, int64_t))y0s_vt(self, 7))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_30_8(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    int64_t r = ((int64_t (*)(void*, uint32_t))y0s_vt(self, 8))(self, a0);
    RET(c, (uint64_t)r);
}
static void sf_30_8(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    int64_t r = ((int64_t (*)(void*, uint32_t))y0s_vt(self, 8))(self, a0);
    RET(c, (uint64_t)r);
}
static void sv_30_9(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    ((void (*)(void*, uint32_t, void*))y0s_vt(self, 9))(self, a0, a1);
}
static void sf_30_9(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    ((void (*)(void*, uint32_t, void*))y0s_vt(self, 9))(self, a0, a1);
}
static void sv_30_10(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, uint32_t, void*, int32_t))y0s_vt(self, 10))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sf_30_10(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, uint32_t, void*, int32_t))y0s_vt(self, 10))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sv_30_11(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    int32_t a3 = (int32_t)ARG(c, 4);
    void* a4 = (void*)ARG(c, 5);
    int32_t r = ((int32_t (*)(void*, uint32_t, void*, uint32_t, int32_t, void*))y0s_vt(self, 11))(self, a0, a1, a2, a3, a4);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_30_11(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    int32_t a3 = (int32_t)ARG(c, 4);
    void* a4 = (void*)ARG(c, 5);
    int32_t r = ((int32_t (*)(void*, uint32_t, void*, uint32_t, int32_t, void*))y0s_vt(self, 11))(self, a0, a1, a2, a3, a4);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_30_12(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    ((void (*)(void*, int32_t, void*, void*))y0s_vt(self, 12))(self, a0, a1, a2);
}
static void sf_30_12(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    ((void (*)(void*, int32_t, void*, void*))y0s_vt(self, 12))(self, a0, a1, a2);
}
static void sv_30_13(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, uint32_t))y0s_vt(self, 13))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_30_13(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, uint32_t))y0s_vt(self, 13))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_30_14(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    int32_t r = ((int32_t (*)(void*, uint32_t, void*, int32_t))y0s_vt(self, 14))(self, a0, a1, a2);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_30_14(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    int32_t r = ((int32_t (*)(void*, uint32_t, void*, int32_t))y0s_vt(self, 14))(self, a0, a1, a2);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_30_15(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint32_t, void*))y0s_vt(self, 15))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_30_15(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint32_t, void*))y0s_vt(self, 15))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_30_16(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    int32_t r = ((int32_t (*)(void*, uint32_t, void*, int32_t, void*))y0s_vt(self, 16))(self, a0, a1, a2, a3);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_30_16(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    int32_t r = ((int32_t (*)(void*, uint32_t, void*, int32_t, void*))y0s_vt(self, 16))(self, a0, a1, a2, a3);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_30_17(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    int32_t r = ((int32_t (*)(void*, uint32_t, void*, int32_t))y0s_vt(self, 17))(self, a0, a1, a2);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_30_17(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    int32_t r = ((int32_t (*)(void*, uint32_t, void*, int32_t))y0s_vt(self, 17))(self, a0, a1, a2);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_30_18(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint32_t, void*))y0s_vt(self, 18))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_30_18(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint32_t, void*))y0s_vt(self, 18))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_30_19(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool a2 = (uint8_t)ARG(c, 3) != 0;
    void* a3 = (void*)ARG(c, 4);
    void* a4 = (void*)ARG(c, 5);
    _Bool r = ((_Bool (*)(void*, void*, void*, _Bool, void*, void*))y0s_vt(self, 19))(self, a0, a1, a2, a3, a4);
    RET(c, (uint8_t)r);
}
static void sf_30_19(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool a2 = (uint8_t)ARG(c, 3) != 0;
    void* a3 = (void*)ARG(c, 4);
    void* a4 = (void*)ARG(c, 5);
    _Bool r = ((_Bool (*)(void*, void*, void*, _Bool, void*, void*))y0s_vt(self, 19))(self, a0, a1, a2, a3, a4);
    RET(c, (uint8_t)r);
}
static void sv_30_20(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    int32_t r = ((int32_t (*)(void*, uint32_t, int32_t, void*, void*))y0s_vt(self, 20))(self, a0, a1, a2, a3);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_30_20(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    int32_t r = ((int32_t (*)(void*, uint32_t, int32_t, void*, void*))y0s_vt(self, 20))(self, a0, a1, a2, a3);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_30_21(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, void*))y0s_vt(self, 21))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_30_21(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, void*))y0s_vt(self, 21))(self, a0);
    RET(c, (uint8_t)r);
}
static void sv_30_22(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t r = ((int32_t (*)(void*))y0s_vt(self, 22))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_30_22(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t r = ((int32_t (*)(void*))y0s_vt(self, 22))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_30_23(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, void*))y0s_vt(self, 23))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_30_23(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, void*))y0s_vt(self, 23))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_30_24(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t r = ((uint32_t (*)(void*))y0s_vt(self, 24))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_30_24(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t r = ((uint32_t (*)(void*))y0s_vt(self, 24))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_30_25(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, uint32_t))y0s_vt(self, 25))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_30_25(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, uint32_t))y0s_vt(self, 25))(self, a0);
    RET(c, (uint8_t)r);
}
static void sv_30_26(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint32_t, uint32_t))y0s_vt(self, 26))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_30_26(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint32_t, uint32_t))y0s_vt(self, 26))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_30_27(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    int32_t r = ((int32_t (*)(void*, uint32_t, void*, int32_t))y0s_vt(self, 27))(self, a0, a1, a2);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_30_27(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    int32_t r = ((int32_t (*)(void*, uint32_t, void*, int32_t))y0s_vt(self, 27))(self, a0, a1, a2);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_30_28(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, void*, int32_t, void*))y0s_vt(self, 28))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sf_30_28(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, void*, int32_t, void*))y0s_vt(self, 28))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sv_30_29(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    int32_t r = ((int32_t (*)(void*, void*, int32_t, void*))y0s_vt(self, 29))(self, a0, a1, a2);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_30_29(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    int32_t r = ((int32_t (*)(void*, void*, int32_t, void*))y0s_vt(self, 29))(self, a0, a1, a2);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_30_30(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    uint32_t r = ((uint32_t (*)(void*, void*, int32_t, int32_t, void*))y0s_vt(self, 30))(self, a0, a1, a2, a3);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_30_30(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    uint32_t r = ((uint32_t (*)(void*, void*, int32_t, int32_t, void*))y0s_vt(self, 30))(self, a0, a1, a2, a3);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_30_31(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint16_t r = ((uint16_t (*)(void*))y0s_vt(self, 31))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_30_31(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint16_t r = ((uint16_t (*)(void*))y0s_vt(self, 31))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_30_32(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t r = ((uint32_t (*)(void*))y0s_vt(self, 32))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_30_32(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t r = ((uint32_t (*)(void*))y0s_vt(self, 32))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_30_33(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, void*))y0s_vt(self, 33))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_30_33(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, void*))y0s_vt(self, 33))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_30_34(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    uint32_t r = ((uint32_t (*)(void*, int32_t, int32_t, void*))y0s_vt(self, 34))(self, a0, a1, a2);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_30_34(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    uint32_t r = ((uint32_t (*)(void*, int32_t, int32_t, void*))y0s_vt(self, 34))(self, a0, a1, a2);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_30_35(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    int32_t r = ((int32_t (*)(void*, void*, void*, void*))y0s_vt(self, 35))(self, a0, a1, a2);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_30_35(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    int32_t r = ((int32_t (*)(void*, void*, void*, void*))y0s_vt(self, 35))(self, a0, a1, a2);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_30_36(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    int32_t a3 = (int32_t)ARG(c, 4);
    void* a4 = (void*)ARG(c, 5);
    uint32_t r = ((uint32_t (*)(void*, void*, void*, int32_t, int32_t, void*))y0s_vt(self, 36))(self, a0, a1, a2, a3, a4);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_30_36(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    int32_t a3 = (int32_t)ARG(c, 4);
    void* a4 = (void*)ARG(c, 5);
    uint32_t r = ((uint32_t (*)(void*, void*, void*, int32_t, int32_t, void*))y0s_vt(self, 36))(self, a0, a1, a2, a3, a4);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_30_37(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, void*, int32_t, void*))y0s_vt(self, 37))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sf_30_37(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, void*, int32_t, void*))y0s_vt(self, 37))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sv_30_38(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, void*, void*, void*))y0s_vt(self, 38))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sf_30_38(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, void*, void*, void*))y0s_vt(self, 38))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sv_30_39(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, void*, int32_t, void*))y0s_vt(self, 39))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sf_30_39(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, void*, int32_t, void*))y0s_vt(self, 39))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sv_30_40(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    ((void (*)(void*, void*))y0s_vt(self, 40))(self, a0);
}
static void sf_30_40(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    ((void (*)(void*, void*))y0s_vt(self, 40))(self, a0);
}
static void sv_30_41(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    ((void (*)(void*))y0s_vt(self, 41))(self);
}
static void sf_30_41(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    ((void (*)(void*))y0s_vt(self, 41))(self);
}
static void sv_30_42(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, int32_t))y0s_vt(self, 42))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_30_42(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    _Bool r = ((_Bool (*)(void*, int32_t))y0s_vt(self, 42))(self, a0);
    RET(c, (uint8_t)r);
}
static void sv_30_43(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    ((void (*)(void*, int32_t, void*))y0s_vt(self, 43))(self, a0, a1);
}
static void sf_30_43(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    ((void (*)(void*, int32_t, void*))y0s_vt(self, 43))(self, a0, a1);
}
static void sv_30_44(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    uint32_t r = ((uint32_t (*)(void*, int32_t, int32_t, void*))y0s_vt(self, 44))(self, a0, a1, a2);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_30_44(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    uint32_t r = ((uint32_t (*)(void*, int32_t, int32_t, void*))y0s_vt(self, 44))(self, a0, a1, a2);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_30_45(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    int32_t r = ((int32_t (*)(void*, uint32_t, void*))y0s_vt(self, 45))(self, a0, a1);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_30_45(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    int32_t r = ((int32_t (*)(void*, uint32_t, void*))y0s_vt(self, 45))(self, a0, a1);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_30_46(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    void* r = ((void* (*)(void*, int32_t))y0s_vt(self, 46))(self, a0);
    RET(c, y0s_wrap(34, r));
}
static void sf_30_46(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    void* r = ((void* (*)(void*, int32_t))y0s_vt(self, 46))(self, a0);
    RET(c, r);
}
static const y0_hostfn vt_30[] = { sv_30_0, sv_30_1, sv_30_2, sv_30_3, sv_30_4, sv_30_5, sv_30_6, sv_30_7, sv_30_8, sv_30_9, sv_30_10, sv_30_11, sv_30_12, sv_30_13, sv_30_14, sv_30_15, sv_30_16, sv_30_17, sv_30_18, sv_30_19, sv_30_20, sv_30_21, sv_30_22, sv_30_23, sv_30_24, sv_30_25, sv_30_26, sv_30_27, sv_30_28, sv_30_29, sv_30_30, sv_30_31, sv_30_32, sv_30_33, sv_30_34, sv_30_35, sv_30_36, sv_30_37, sv_30_38, sv_30_39, sv_30_40, sv_30_41, sv_30_42, sv_30_43, sv_30_44, sv_30_45, sv_30_46 };
static void sv_31_0(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    void* r = ((void* (*)(void*, int32_t))y0s_vt(self, 0))(self, a0);
    RET(c, (uint64_t)r);
}
static void sf_31_0(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    void* r = ((void* (*)(void*, int32_t))y0s_vt(self, 0))(self, a0);
    RET(c, (uint64_t)r);
}
static void sv_31_1(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, void*))y0s_vt(self, 1))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_31_1(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, void*))y0s_vt(self, 1))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_31_2(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    float r = ((float (*)(void*, void*))y0s_vt(self, 2))(self, a0);
    memset(&c->xmm[0], 0, 16); memcpy(&c->xmm[0], &r, sizeof r);
}
static void sf_31_2(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    float r = ((float (*)(void*, void*))y0s_vt(self, 2))(self, a0);
    memset(&c->xmm[0], 0, 16); memcpy(&c->xmm[0], &r, sizeof r);
}
static void sv_31_3(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    int32_t r = ((int32_t (*)(void*, void*, void*))y0s_vt(self, 3))(self, a0, a1);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_31_3(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    int32_t r = ((int32_t (*)(void*, void*, void*))y0s_vt(self, 3))(self, a0, a1);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_31_4(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, void*))y0s_vt(self, 4))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_31_4(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, void*))y0s_vt(self, 4))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_31_5(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    ((void (*)(void*, void*, void*, int32_t))y0s_vt(self, 5))(self, a0, a1, a2);
}
static void sf_31_5(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    ((void (*)(void*, void*, void*, int32_t))y0s_vt(self, 5))(self, a0, a1, a2);
}
static void sv_31_6(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, void*, void*))y0s_vt(self, 6))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_31_6(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, void*, void*))y0s_vt(self, 6))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_31_7(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    float a0; memcpy(&a0, &c->xmm[1].f[0], sizeof a0);
    _Bool r = ((_Bool (*)(void*, float))y0s_vt(self, 7))(self, a0);
    RET(c, (uint8_t)r);
}
static void sf_31_7(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    float a0; memcpy(&a0, &c->xmm[1].f[0], sizeof a0);
    _Bool r = ((_Bool (*)(void*, float))y0s_vt(self, 7))(self, a0);
    RET(c, (uint8_t)r);
}
static void sv_31_8(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    int32_t r = ((int32_t (*)(void*, uint32_t, void*))y0s_vt(self, 8))(self, a0, a1);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_31_8(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    int32_t r = ((int32_t (*)(void*, uint32_t, void*))y0s_vt(self, 8))(self, a0, a1);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_31_9(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, uint32_t))y0s_vt(self, 9))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_31_9(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, uint32_t))y0s_vt(self, 9))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_31_10(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t r = ((int32_t (*)(void*))y0s_vt(self, 10))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_31_10(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t r = ((int32_t (*)(void*))y0s_vt(self, 10))(self);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_31_11(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    int32_t r = ((int32_t (*)(void*, void*, int32_t))y0s_vt(self, 11))(self, a0, a1);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_31_11(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    int32_t r = ((int32_t (*)(void*, void*, int32_t))y0s_vt(self, 11))(self, a0, a1);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_31_12(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int64_t r = ((int64_t (*)(void*))y0s_vt(self, 12))(self);
    RET(c, (uint64_t)r);
}
static void sf_31_12(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int64_t r = ((int64_t (*)(void*))y0s_vt(self, 12))(self);
    RET(c, (uint64_t)r);
}
static void sv_31_13(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    void* a1 = y0s_fnptr("FSteamNetworkingSocketsDebugOutput", "ISteamNetworkingUtils::SetDebugOutputFunction", ARG(c, 2));
    ((void (*)(void*, int32_t, void*))y0s_vt(self, 13))(self, a0, a1);
}
static void sf_31_13(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    void* a1 = y0s_fnptr("FSteamNetworkingSocketsDebugOutput", "ISteamNetworkingUtils::SetDebugOutputFunction", ARG(c, 2));
    ((void (*)(void*, int32_t, void*))y0s_vt(self, 13))(self, a0, a1);
}
static void sv_31_14(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, uint32_t))y0s_vt(self, 14))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_31_14(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, uint32_t))y0s_vt(self, 14))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_31_15(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    int32_t r = ((int32_t (*)(void*, void*, void*))y0s_vt(self, 15))(self, a0, a1);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_31_15(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    int32_t r = ((int32_t (*)(void*, void*, void*))y0s_vt(self, 15))(self, a0, a1);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_31_16(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    int64_t a2 = (int64_t)ARG(c, 3);
    int32_t a3 = (int32_t)ARG(c, 4);
    void* a4 = (void*)ARG(c, 5);
    _Bool r = ((_Bool (*)(void*, int32_t, int32_t, int64_t, int32_t, void*))y0s_vt(self, 16))(self, a0, a1, a2, a3, a4);
    RET(c, (uint8_t)r);
}
static void sf_31_16(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    int64_t a2 = (int64_t)ARG(c, 3);
    int32_t a3 = (int32_t)ARG(c, 4);
    void* a4 = (void*)ARG(c, 5);
    _Bool r = ((_Bool (*)(void*, int32_t, int32_t, int64_t, int32_t, void*))y0s_vt(self, 16))(self, a0, a1, a2, a3, a4);
    RET(c, (uint8_t)r);
}
static void sv_31_17(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    int64_t a2 = (int64_t)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    void* a4 = (void*)ARG(c, 5);
    void* a5 = (void*)ARG(c, 6);
    int32_t r = ((int32_t (*)(void*, int32_t, int32_t, int64_t, void*, void*, void*))y0s_vt(self, 17))(self, a0, a1, a2, a3, a4, a5);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_31_17(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    int64_t a2 = (int64_t)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    void* a4 = (void*)ARG(c, 5);
    void* a5 = (void*)ARG(c, 6);
    int32_t r = ((int32_t (*)(void*, int32_t, int32_t, int64_t, void*, void*, void*))y0s_vt(self, 17))(self, a0, a1, a2, a3, a4, a5);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_31_18(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* r = ((void* (*)(void*, int32_t, void*, void*))y0s_vt(self, 18))(self, a0, a1, a2);
    RET(c, (uint64_t)r);
}
static void sf_31_18(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* r = ((void* (*)(void*, int32_t, void*, void*))y0s_vt(self, 18))(self, a0, a1, a2);
    RET(c, (uint64_t)r);
}
static void sv_31_19(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    _Bool a1 = (uint8_t)ARG(c, 2) != 0;
    int32_t r = ((int32_t (*)(void*, int32_t, _Bool))y0s_vt(self, 19))(self, a0, a1);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_31_19(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    _Bool a1 = (uint8_t)ARG(c, 2) != 0;
    int32_t r = ((int32_t (*)(void*, int32_t, _Bool))y0s_vt(self, 19))(self, a0, a1);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_31_20(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    _Bool a3 = (uint8_t)ARG(c, 4) != 0;
    ((void (*)(void*, void*, void*, uint32_t, _Bool))y0s_vt(self, 20))(self, a0, a1, a2, a3);
}
static void sf_31_20(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    _Bool a3 = (uint8_t)ARG(c, 4) != 0;
    ((void (*)(void*, void*, void*, uint32_t, _Bool))y0s_vt(self, 20))(self, a0, a1, a2, a3);
}
static void sv_31_21(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, void*, void*))y0s_vt(self, 21))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_31_21(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, void*, void*))y0s_vt(self, 21))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_31_22(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, void*))y0s_vt(self, 22))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_31_22(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t r = ((int32_t (*)(void*, void*))y0s_vt(self, 22))(self, a0);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_31_23(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    ((void (*)(void*, void*, void*, uint32_t))y0s_vt(self, 23))(self, a0, a1, a2);
}
static void sf_31_23(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    ((void (*)(void*, void*, void*, uint32_t))y0s_vt(self, 23))(self, a0, a1, a2);
}
static void sv_31_24(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, void*, void*))y0s_vt(self, 24))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_31_24(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, void*, void*))y0s_vt(self, 24))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static const y0_hostfn vt_31[] = { sv_31_0, sv_31_1, sv_31_2, sv_31_3, sv_31_4, sv_31_5, sv_31_6, sv_31_7, sv_31_8, sv_31_9, sv_31_10, sv_31_11, sv_31_12, sv_31_13, sv_31_14, sv_31_15, sv_31_16, sv_31_17, sv_31_18, sv_31_19, sv_31_20, sv_31_21, sv_31_22, sv_31_23, sv_31_24 };
static void sv_32_0(y0_ctx* c) {
    y0s_warn("private method bool ISteamGameServer::InitGameServer(uint32, uint16, uint16, uint32, AppId_t, const char *) is not bridged, returning 0");
    RET(c, 0);
}
static void sv_32_1(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    ((void (*)(void*, void*))y0s_vt(self, 1))(self, a0);
}
static void sf_32_1(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    ((void (*)(void*, void*))y0s_vt(self, 1))(self, a0);
}
static void sv_32_2(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    ((void (*)(void*, void*))y0s_vt(self, 2))(self, a0);
}
static void sf_32_2(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    ((void (*)(void*, void*))y0s_vt(self, 2))(self, a0);
}
static void sv_32_3(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    ((void (*)(void*, void*))y0s_vt(self, 3))(self, a0);
}
static void sf_32_3(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    ((void (*)(void*, void*))y0s_vt(self, 3))(self, a0);
}
static void sv_32_4(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool a0 = (uint8_t)ARG(c, 1) != 0;
    ((void (*)(void*, _Bool))y0s_vt(self, 4))(self, a0);
}
static void sf_32_4(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool a0 = (uint8_t)ARG(c, 1) != 0;
    ((void (*)(void*, _Bool))y0s_vt(self, 4))(self, a0);
}
static void sv_32_5(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    ((void (*)(void*, void*))y0s_vt(self, 5))(self, a0);
}
static void sf_32_5(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    ((void (*)(void*, void*))y0s_vt(self, 5))(self, a0);
}
static void sv_32_6(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    ((void (*)(void*))y0s_vt(self, 6))(self);
}
static void sf_32_6(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    ((void (*)(void*))y0s_vt(self, 6))(self);
}
static void sv_32_7(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    ((void (*)(void*))y0s_vt(self, 7))(self);
}
static void sf_32_7(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    ((void (*)(void*))y0s_vt(self, 7))(self);
}
static void sv_32_8(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 8))(self);
    RET(c, (uint8_t)r);
}
static void sf_32_8(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 8))(self);
    RET(c, (uint8_t)r);
}
static void sv_32_9(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 9))(self);
    RET(c, (uint8_t)r);
}
static void sf_32_9(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 9))(self);
    RET(c, (uint8_t)r);
}
static void sv_32_10(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t ret = ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*))y0s_vt(self, 10))(self);
    memcpy((void*)ret, &r, 8);
    RET(c, ret);
}
static void sf_32_10(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t r = ((uint64_t (*)(void*))y0s_vt(self, 10))(self);
    RET(c, r);
}
static void sv_32_11(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 11))(self);
    RET(c, (uint8_t)r);
}
static void sf_32_11(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool r = ((_Bool (*)(void*))y0s_vt(self, 11))(self);
    RET(c, (uint8_t)r);
}
static void sv_32_12(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    ((void (*)(void*, int32_t))y0s_vt(self, 12))(self, a0);
}
static void sf_32_12(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    ((void (*)(void*, int32_t))y0s_vt(self, 12))(self, a0);
}
static void sv_32_13(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    ((void (*)(void*, int32_t))y0s_vt(self, 13))(self, a0);
}
static void sf_32_13(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    int32_t a0 = (int32_t)ARG(c, 1);
    ((void (*)(void*, int32_t))y0s_vt(self, 13))(self, a0);
}
static void sv_32_14(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    ((void (*)(void*, void*))y0s_vt(self, 14))(self, a0);
}
static void sf_32_14(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    ((void (*)(void*, void*))y0s_vt(self, 14))(self, a0);
}
static void sv_32_15(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    ((void (*)(void*, void*))y0s_vt(self, 15))(self, a0);
}
static void sf_32_15(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    ((void (*)(void*, void*))y0s_vt(self, 15))(self, a0);
}
static void sv_32_16(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool a0 = (uint8_t)ARG(c, 1) != 0;
    ((void (*)(void*, _Bool))y0s_vt(self, 16))(self, a0);
}
static void sf_32_16(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool a0 = (uint8_t)ARG(c, 1) != 0;
    ((void (*)(void*, _Bool))y0s_vt(self, 16))(self, a0);
}
static void sv_32_17(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint16_t a0 = (uint16_t)ARG(c, 1);
    ((void (*)(void*, uint16_t))y0s_vt(self, 17))(self, a0);
}
static void sf_32_17(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint16_t a0 = (uint16_t)ARG(c, 1);
    ((void (*)(void*, uint16_t))y0s_vt(self, 17))(self, a0);
}
static void sv_32_18(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    ((void (*)(void*, void*))y0s_vt(self, 18))(self, a0);
}
static void sf_32_18(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    ((void (*)(void*, void*))y0s_vt(self, 18))(self, a0);
}
static void sv_32_19(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    ((void (*)(void*))y0s_vt(self, 19))(self);
}
static void sf_32_19(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    ((void (*)(void*))y0s_vt(self, 19))(self);
}
static void sv_32_20(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    ((void (*)(void*, void*, void*))y0s_vt(self, 20))(self, a0, a1);
}
static void sf_32_20(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    ((void (*)(void*, void*, void*))y0s_vt(self, 20))(self, a0, a1);
}
static void sv_32_21(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    ((void (*)(void*, void*))y0s_vt(self, 21))(self, a0);
}
static void sf_32_21(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    ((void (*)(void*, void*))y0s_vt(self, 21))(self, a0);
}
static void sv_32_22(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    ((void (*)(void*, void*))y0s_vt(self, 22))(self, a0);
}
static void sf_32_22(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    ((void (*)(void*, void*))y0s_vt(self, 22))(self, a0);
}
static void sv_32_23(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    ((void (*)(void*, void*))y0s_vt(self, 23))(self, a0);
}
static void sf_32_23(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    ((void (*)(void*, void*))y0s_vt(self, 23))(self, a0);
}
static void sv_32_24(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool a0 = (uint8_t)ARG(c, 1) != 0;
    ((void (*)(void*, _Bool))y0s_vt(self, 24))(self, a0);
}
static void sf_32_24(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    _Bool a0 = (uint8_t)ARG(c, 1) != 0;
    ((void (*)(void*, _Bool))y0s_vt(self, 24))(self, a0);
}
static void sv_32_25(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    uint32_t r = ((uint32_t (*)(void*, void*, int32_t, void*, void*))y0s_vt(self, 25))(self, a0, a1, a2, a3);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_32_25(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    uint32_t r = ((uint32_t (*)(void*, void*, int32_t, void*, void*))y0s_vt(self, 25))(self, a0, a1, a2, a3);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_32_26(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    uint64_t a2 = (uint64_t)ARG(c, 3);
    int32_t r = ((int32_t (*)(void*, void*, int32_t, uint64_t))y0s_vt(self, 26))(self, a0, a1, a2);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_32_26(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    uint64_t a2 = (uint64_t)ARG(c, 3);
    int32_t r = ((int32_t (*)(void*, void*, int32_t, uint64_t))y0s_vt(self, 26))(self, a0, a1, a2);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_32_27(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    ((void (*)(void*, uint64_t))y0s_vt(self, 27))(self, a0);
}
static void sf_32_27(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    ((void (*)(void*, uint64_t))y0s_vt(self, 27))(self, a0);
}
static void sv_32_28(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    ((void (*)(void*, uint32_t))y0s_vt(self, 28))(self, a0);
}
static void sf_32_28(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    ((void (*)(void*, uint32_t))y0s_vt(self, 28))(self, a0);
}
static void sv_32_29(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    int32_t r = ((int32_t (*)(void*, uint64_t, uint32_t))y0s_vt(self, 29))(self, a0, a1);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_32_29(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint32_t a1 = (uint32_t)ARG(c, 2);
    int32_t r = ((int32_t (*)(void*, uint64_t, uint32_t))y0s_vt(self, 29))(self, a0, a1);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_32_30(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, uint64_t))y0s_vt(self, 30))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_32_30(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t a1 = (uint64_t)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, uint64_t))y0s_vt(self, 30))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_32_31(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    ((void (*)(void*))y0s_vt(self, 31))(self);
}
static void sf_32_31(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    ((void (*)(void*))y0s_vt(self, 31))(self);
}
static void sv_32_32(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t r = ((uint64_t (*)(void*))y0s_vt(self, 32))(self);
    RET(c, (uint64_t)r);
}
static void sf_32_32(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t r = ((uint64_t (*)(void*))y0s_vt(self, 32))(self);
    RET(c, (uint64_t)r);
}
static void sv_32_33(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t ret = ARG(c, 1);
    y0s_b20 r = ((y0s_b20 (*)(void*))y0s_vt(self, 33))(self);
    y0s_n2g(183, (void*)ret, &r);
    RET(c, ret);
}
static void sf_32_33(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 1));
    uint64_t ret = ARG(c, 0);
    y0s_b20 r = ((y0s_b20 (*)(void*))y0s_vt(self, 33))(self);
    y0s_n2g(183, (void*)ret, &r);
    RET(c, ret);
}
static void sv_32_34(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    uint16_t a3 = (uint16_t)ARG(c, 4);
    _Bool r = ((_Bool (*)(void*, void*, int32_t, uint32_t, uint16_t))y0s_vt(self, 34))(self, a0, a1, a2, a3);
    RET(c, (uint8_t)r);
}
static void sf_32_34(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    uint16_t a3 = (uint16_t)ARG(c, 4);
    _Bool r = ((_Bool (*)(void*, void*, int32_t, uint32_t, uint16_t))y0s_vt(self, 34))(self, a0, a1, a2, a3);
    RET(c, (uint8_t)r);
}
static void sv_32_35(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    int32_t r = ((int32_t (*)(void*, void*, int32_t, void*, void*))y0s_vt(self, 35))(self, a0, a1, a2, a3);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_32_35(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    int32_t r = ((int32_t (*)(void*, void*, int32_t, void*, void*))y0s_vt(self, 35))(self, a0, a1, a2, a3);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_32_36(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, uint64_t))y0s_vt(self, 36))(self, a0);
    RET(c, (uint64_t)r);
}
static void sf_32_36(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, uint64_t))y0s_vt(self, 36))(self, a0);
    RET(c, (uint64_t)r);
}
static void sv_32_37(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, uint64_t))y0s_vt(self, 37))(self, a0);
    RET(c, (uint64_t)r);
}
static void sf_32_37(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, uint64_t))y0s_vt(self, 37))(self, a0);
    RET(c, (uint64_t)r);
}
static void sv_32_38(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    _Bool r = ((_Bool (*)(void*, uint32_t, void*, uint32_t, void*))y0s_vt(self, 38))(self, a0, a1, a2, a3);
    RET(c, (uint8_t)r);
}
static void sf_32_38(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint32_t a0 = (uint32_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    void* a3 = (void*)ARG(c, 4);
    _Bool r = ((_Bool (*)(void*, uint32_t, void*, uint32_t, void*))y0s_vt(self, 38))(self, a0, a1, a2, a3);
    RET(c, (uint8_t)r);
}
static void sv_32_39(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t ret = ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*))y0s_vt(self, 39))(self);
    memcpy((void*)ret, &r, 8);
    RET(c, ret);
}
static void sf_32_39(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t r = ((uint64_t (*)(void*))y0s_vt(self, 39))(self);
    RET(c, r);
}
static void sv_32_40(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    ((void (*)(void*, uint64_t))y0s_vt(self, 40))(self, a0);
}
static void sf_32_40(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    ((void (*)(void*, uint64_t))y0s_vt(self, 40))(self, a0);
}
static void sv_32_41(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*, uint32_t))y0s_vt(self, 41))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sf_32_41(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*, uint32_t))y0s_vt(self, 41))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sv_32_42(y0_ctx* c) {
    y0s_warn("private method void ISteamGameServer::SetMasterServerHeartbeatInterval_DEPRECATED(int) is not bridged, returning 0");
    RET(c, 0);
}
static void sv_32_43(y0_ctx* c) {
    void* self = y0s_self(c->rcx);
    RET(c, ((uint64_t (*)(void*))y0s_vt(self, 43))(self));
}
static const y0_hostfn vt_32[] = { sv_32_0, sv_32_1, sv_32_2, sv_32_3, sv_32_4, sv_32_5, sv_32_6, sv_32_7, sv_32_8, sv_32_9, sv_32_10, sv_32_11, sv_32_12, sv_32_13, sv_32_14, sv_32_15, sv_32_16, sv_32_17, sv_32_18, sv_32_19, sv_32_20, sv_32_21, sv_32_22, sv_32_23, sv_32_24, sv_32_25, sv_32_26, sv_32_27, sv_32_28, sv_32_29, sv_32_30, sv_32_31, sv_32_32, sv_32_33, sv_32_34, sv_32_35, sv_32_36, sv_32_37, sv_32_38, sv_32_39, sv_32_40, sv_32_41, sv_32_42, sv_32_43 };
static void sv_33_0(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, uint64_t))y0s_vt(self, 0))(self, a0);
    RET(c, (uint64_t)r);
}
static void sf_33_0(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, uint64_t))y0s_vt(self, 0))(self, a0);
    RET(c, (uint64_t)r);
}
static void sv_33_1(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*, void*))y0s_vt(self, 1))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sf_33_1(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*, void*))y0s_vt(self, 1))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sv_33_2(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*, void*))y0s_vt(self, 2))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sf_33_2(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*, void*))y0s_vt(self, 2))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sv_33_3(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*, void*))y0s_vt(self, 3))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sf_33_3(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    void* a2 = (void*)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*, void*))y0s_vt(self, 3))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sv_33_4(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*, int32_t))y0s_vt(self, 4))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sf_33_4(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    int32_t a2 = (int32_t)ARG(c, 3);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*, int32_t))y0s_vt(self, 4))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sv_33_5(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    float a2; memcpy(&a2, &c->xmm[3].f[0], sizeof a2);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*, float))y0s_vt(self, 5))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sf_33_5(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    float a2; memcpy(&a2, &c->xmm[3].f[0], sizeof a2);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*, float))y0s_vt(self, 5))(self, a0, a1, a2);
    RET(c, (uint8_t)r);
}
static void sv_33_6(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    float a2; memcpy(&a2, &c->xmm[3].f[0], sizeof a2);
    double a3; memcpy(&a3, (void*)(c->rsp + 40), sizeof a3);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*, float, double))y0s_vt(self, 6))(self, a0, a1, a2, a3);
    RET(c, (uint8_t)r);
}
static void sf_33_6(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    float a2; memcpy(&a2, &c->xmm[3].f[0], sizeof a2);
    double a3; memcpy(&a3, (void*)(c->rsp + 40), sizeof a3);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*, float, double))y0s_vt(self, 6))(self, a0, a1, a2, a3);
    RET(c, (uint8_t)r);
}
static void sv_33_7(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*))y0s_vt(self, 7))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_33_7(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*))y0s_vt(self, 7))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_33_8(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*))y0s_vt(self, 8))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sf_33_8(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    _Bool r = ((_Bool (*)(void*, uint64_t, void*))y0s_vt(self, 8))(self, a0, a1);
    RET(c, (uint8_t)r);
}
static void sv_33_9(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, uint64_t))y0s_vt(self, 9))(self, a0);
    RET(c, (uint64_t)r);
}
static void sf_33_9(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    uint64_t a0 = (uint64_t)ARG(c, 1);
    uint64_t r = ((uint64_t (*)(void*, uint64_t))y0s_vt(self, 9))(self, a0);
    RET(c, (uint64_t)r);
}
static const y0_hostfn vt_33[] = { sv_33_0, sv_33_2, sv_33_1, sv_33_3, sv_33_5, sv_33_4, sv_33_6, sv_33_7, sv_33_8, sv_33_9 };
static void sv_34_0(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    ((void (*)(void*))y0s_vt(self, 0))(self);
}
static void sf_34_0(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    ((void (*)(void*))y0s_vt(self, 0))(self);
}
static void sv_34_1(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    int32_t a3 = (int32_t)ARG(c, 4);
    int32_t r = ((int32_t (*)(void*, void*, void*, uint32_t, int32_t))y0s_vt(self, 1))(self, a0, a1, a2, a3);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_34_1(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    void* a1 = (void*)ARG(c, 2);
    uint32_t a2 = (uint32_t)ARG(c, 3);
    int32_t a3 = (int32_t)ARG(c, 4);
    int32_t r = ((int32_t (*)(void*, void*, void*, uint32_t, int32_t))y0s_vt(self, 1))(self, a0, a1, a2, a3);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_34_2(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    int32_t r = ((int32_t (*)(void*, void*, int32_t))y0s_vt(self, 2))(self, a0, a1);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sf_34_2(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    int32_t a1 = (int32_t)ARG(c, 2);
    int32_t r = ((int32_t (*)(void*, void*, int32_t))y0s_vt(self, 2))(self, a0, a1);
    RET(c, (uint64_t)(uint32_t)r);
}
static void sv_34_3(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    ((void (*)(void*, void*))y0s_vt(self, 3))(self, a0);
}
static void sf_34_3(y0_ctx* c) {
    void* self = y0s_self(ARG(c, 0));
    void* a0 = (void*)ARG(c, 1);
    ((void (*)(void*, void*))y0s_vt(self, 3))(self, a0);
}
static const y0_hostfn vt_34[] = { sv_34_0, sv_34_1, sv_34_2, sv_34_3 };
const y0s_iface y0s_ifaces[] = {
    { "ISteamClient", "SteamClient020", 42, vt_0, 0, NULL },
    { "ISteamUser", "SteamUser023", 33, vt_1, 0, NULL },
    { "ISteamFriends", "SteamFriends017", 80, vt_2, 0, NULL },
    { "ISteamUtils", "SteamUtils010", 38, vt_3, 0, NULL },
    { "ISteamMatchmaking", "SteamMatchMaking009", 38, vt_4, 0, NULL },
    { "ISteamMatchmakingServerListResponse", "", 3, NULL, 1, pv_5 },
    { "ISteamMatchmakingPingResponse", "", 2, NULL, 1, pv_6 },
    { "ISteamMatchmakingPlayersResponse", "", 3, NULL, 1, pv_7 },
    { "ISteamMatchmakingRulesResponse", "", 3, NULL, 1, pv_8 },
    { "ISteamMatchmakingServers", "SteamMatchMakingServers002", 17, vt_9, 0, NULL },
    { "ISteamGameSearch", "SteamMatchGameSearch001", 14, vt_10, 0, NULL },
    { "ISteamParties", "SteamParties002", 12, vt_11, 0, NULL },
    { "ISteamRemoteStorage", "STEAMREMOTESTORAGE_INTERFACE_VERSION016", 59, vt_12, 0, NULL },
    { "ISteamUserStats", "STEAMUSERSTATS_INTERFACE_VERSION012", 45, vt_13, 0, NULL },
    { "ISteamApps", "STEAMAPPS_INTERFACE_VERSION008", 30, vt_14, 0, NULL },
    { "ISteamNetworking", "SteamNetworking006", 22, vt_15, 0, NULL },
    { "ISteamScreenshots", "STEAMSCREENSHOTS_INTERFACE_VERSION003", 9, vt_16, 0, NULL },
    { "ISteamMusic", "STEAMMUSIC_INTERFACE_VERSION001", 9, vt_17, 0, NULL },
    { "ISteamMusicRemote", "STEAMMUSICREMOTE_INTERFACE_VERSION001", 32, vt_18, 0, NULL },
    { "ISteamHTTP", "STEAMHTTP_INTERFACE_VERSION003", 25, vt_19, 0, NULL },
    { "ISteamInput", "SteamInput006", 48, vt_20, 0, NULL },
    { "ISteamController", "SteamController008", 34, vt_21, 0, NULL },
    { "ISteamUGC", "STEAMUGC_INTERFACE_VERSION017", 89, vt_22, 0, NULL },
    { "ISteamAppList", "STEAMAPPLIST_INTERFACE_VERSION001", 5, vt_23, 0, NULL },
    { "ISteamHTMLSurface", "STEAMHTMLSURFACE_INTERFACE_VERSION_005", 39, vt_24, 0, NULL },
    { "ISteamInventory", "STEAMINVENTORY_INTERFACE_V003", 38, vt_25, 0, NULL },
    { "ISteamVideo", "STEAMVIDEO_INTERFACE_V002", 4, vt_26, 0, NULL },
    { "ISteamParentalSettings", "STEAMPARENTALSETTINGS_INTERFACE_VERSION001", 6, vt_27, 0, NULL },
    { "ISteamRemotePlay", "STEAMREMOTEPLAY_INTERFACE_VERSION001", 7, vt_28, 0, NULL },
    { "ISteamNetworkingMessages", "SteamNetworkingMessages002", 6, vt_29, 0, NULL },
    { "ISteamNetworkingSockets", "SteamNetworkingSockets012", 47, vt_30, 0, NULL },
    { "ISteamNetworkingUtils", "SteamNetworkingUtils004", 25, vt_31, 0, NULL },
    { "ISteamGameServer", "SteamGameServer015", 44, vt_32, 0, NULL },
    { "ISteamGameServerStats", "SteamGameServerStats001", 10, vt_33, 0, NULL },
    { "ISteamNetworkingFakeUDPPort", "", 4, vt_34, 0, NULL },
};
const int y0s_nifaces = 35;
const y0s_flat y0s_flats[] = {
    { "SteamAPI_ISteamAppList_GetAppBuildId", sf_23_4 },
    { "SteamAPI_ISteamAppList_GetAppInstallDir", sf_23_3 },
    { "SteamAPI_ISteamAppList_GetAppName", sf_23_2 },
    { "SteamAPI_ISteamAppList_GetInstalledApps", sf_23_1 },
    { "SteamAPI_ISteamAppList_GetNumInstalledApps", sf_23_0 },
    { "SteamAPI_ISteamApps_BGetDLCDataByIndex", sf_14_11 },
    { "SteamAPI_ISteamApps_BIsAppInstalled", sf_14_19 },
    { "SteamAPI_ISteamApps_BIsCybercafe", sf_14_2 },
    { "SteamAPI_ISteamApps_BIsDlcInstalled", sf_14_7 },
    { "SteamAPI_ISteamApps_BIsLowViolence", sf_14_1 },
    { "SteamAPI_ISteamApps_BIsSubscribed", sf_14_0 },
    { "SteamAPI_ISteamApps_BIsSubscribedApp", sf_14_6 },
    { "SteamAPI_ISteamApps_BIsSubscribedFromFamilySharing", sf_14_27 },
    { "SteamAPI_ISteamApps_BIsSubscribedFromFreeWeekend", sf_14_9 },
    { "SteamAPI_ISteamApps_BIsTimedTrial", sf_14_28 },
    { "SteamAPI_ISteamApps_BIsVACBanned", sf_14_3 },
    { "SteamAPI_ISteamApps_GetAppBuildId", sf_14_23 },
    { "SteamAPI_ISteamApps_GetAppInstallDir", sf_14_18 },
    { "SteamAPI_ISteamApps_GetAppOwner", sf_14_20 },
    { "SteamAPI_ISteamApps_GetAvailableGameLanguages", sf_14_5 },
    { "SteamAPI_ISteamApps_GetCurrentBetaName", sf_14_15 },
    { "SteamAPI_ISteamApps_GetCurrentGameLanguage", sf_14_4 },
    { "SteamAPI_ISteamApps_GetDLCCount", sf_14_10 },
    { "SteamAPI_ISteamApps_GetDlcDownloadProgress", sf_14_22 },
    { "SteamAPI_ISteamApps_GetEarliestPurchaseUnixTime", sf_14_8 },
    { "SteamAPI_ISteamApps_GetFileDetails", sf_14_25 },
    { "SteamAPI_ISteamApps_GetInstalledDepots", sf_14_17 },
    { "SteamAPI_ISteamApps_GetLaunchCommandLine", sf_14_26 },
    { "SteamAPI_ISteamApps_GetLaunchQueryParam", sf_14_21 },
    { "SteamAPI_ISteamApps_InstallDLC", sf_14_12 },
    { "SteamAPI_ISteamApps_MarkContentCorrupt", sf_14_16 },
    { "SteamAPI_ISteamApps_RequestAllProofOfPurchaseKeys", sf_14_24 },
    { "SteamAPI_ISteamApps_RequestAppProofOfPurchaseKey", sf_14_14 },
    { "SteamAPI_ISteamApps_SetDlcContext", sf_14_29 },
    { "SteamAPI_ISteamApps_UninstallDLC", sf_14_13 },
    { "SteamAPI_ISteamClient_BReleaseSteamPipe", sf_0_1 },
    { "SteamAPI_ISteamClient_BShutdownIfAllPipesClosed", sf_0_23 },
    { "SteamAPI_ISteamClient_ConnectToGlobalUser", sf_0_2 },
    { "SteamAPI_ISteamClient_CreateLocalUser", sf_0_3 },
    { "SteamAPI_ISteamClient_CreateSteamPipe", sf_0_0 },
    { "SteamAPI_ISteamClient_GetIPCCallCount", sf_0_21 },
    { "SteamAPI_ISteamClient_GetISteamAppList", sf_0_28 },
    { "SteamAPI_ISteamClient_GetISteamApps", sf_0_15 },
    { "SteamAPI_ISteamClient_GetISteamController", sf_0_26 },
    { "SteamAPI_ISteamClient_GetISteamFriends", sf_0_8 },
    { "SteamAPI_ISteamClient_GetISteamGameSearch", sf_0_19 },
    { "SteamAPI_ISteamClient_GetISteamGameServer", sf_0_6 },
    { "SteamAPI_ISteamClient_GetISteamGameServerStats", sf_0_14 },
    { "SteamAPI_ISteamClient_GetISteamGenericInterface", sf_0_12 },
    { "SteamAPI_ISteamClient_GetISteamHTMLSurface", sf_0_31 },
    { "SteamAPI_ISteamClient_GetISteamHTTP", sf_0_24 },
    { "SteamAPI_ISteamClient_GetISteamInput", sf_0_38 },
    { "SteamAPI_ISteamClient_GetISteamInventory", sf_0_35 },
    { "SteamAPI_ISteamClient_GetISteamMatchmaking", sf_0_10 },
    { "SteamAPI_ISteamClient_GetISteamMatchmakingServers", sf_0_11 },
    { "SteamAPI_ISteamClient_GetISteamMusic", sf_0_29 },
    { "SteamAPI_ISteamClient_GetISteamMusicRemote", sf_0_30 },
    { "SteamAPI_ISteamClient_GetISteamNetworking", sf_0_16 },
    { "SteamAPI_ISteamClient_GetISteamParentalSettings", sf_0_37 },
    { "SteamAPI_ISteamClient_GetISteamParties", sf_0_39 },
    { "SteamAPI_ISteamClient_GetISteamRemotePlay", sf_0_40 },
    { "SteamAPI_ISteamClient_GetISteamRemoteStorage", sf_0_17 },
    { "SteamAPI_ISteamClient_GetISteamScreenshots", sf_0_18 },
    { "SteamAPI_ISteamClient_GetISteamUGC", sf_0_27 },
    { "SteamAPI_ISteamClient_GetISteamUser", sf_0_5 },
    { "SteamAPI_ISteamClient_GetISteamUserStats", sf_0_13 },
    { "SteamAPI_ISteamClient_GetISteamUtils", sf_0_9 },
    { "SteamAPI_ISteamClient_GetISteamVideo", sf_0_36 },
    { "SteamAPI_ISteamClient_ReleaseUser", sf_0_4 },
    { "SteamAPI_ISteamClient_SetLocalIPBinding", sf_0_7 },
    { "SteamAPI_ISteamClient_SetWarningMessageHook", sf_0_22 },
    { "SteamAPI_ISteamController_ActivateActionSet", sf_21_5 },
    { "SteamAPI_ISteamController_ActivateActionSetLayer", sf_21_7 },
    { "SteamAPI_ISteamController_DeactivateActionSetLayer", sf_21_8 },
    { "SteamAPI_ISteamController_DeactivateAllActionSetLayers", sf_21_9 },
    { "SteamAPI_ISteamController_GetActionOriginFromXboxOrigin", sf_21_31 },
    { "SteamAPI_ISteamController_GetActionSetHandle", sf_21_4 },
    { "SteamAPI_ISteamController_GetActiveActionSetLayers", sf_21_10 },
    { "SteamAPI_ISteamController_GetAnalogActionData", sf_21_15 },
    { "SteamAPI_ISteamController_GetAnalogActionHandle", sf_21_14 },
    { "SteamAPI_ISteamController_GetAnalogActionOrigins", sf_21_16 },
    { "SteamAPI_ISteamController_GetConnectedControllers", sf_21_3 },
    { "SteamAPI_ISteamController_GetControllerBindingRevision", sf_21_33 },
    { "SteamAPI_ISteamController_GetControllerForGamepadIndex", sf_21_27 },
    { "SteamAPI_ISteamController_GetCurrentActionSet", sf_21_6 },
    { "SteamAPI_ISteamController_GetDigitalActionData", sf_21_12 },
    { "SteamAPI_ISteamController_GetDigitalActionHandle", sf_21_11 },
    { "SteamAPI_ISteamController_GetDigitalActionOrigins", sf_21_13 },
    { "SteamAPI_ISteamController_GetGamepadIndexForController", sf_21_28 },
    { "SteamAPI_ISteamController_GetGlyphForActionOrigin", sf_21_17 },
    { "SteamAPI_ISteamController_GetGlyphForXboxOrigin", sf_21_30 },
    { "SteamAPI_ISteamController_GetInputTypeForHandle", sf_21_26 },
    { "SteamAPI_ISteamController_GetMotionData", sf_21_20 },
    { "SteamAPI_ISteamController_GetStringForActionOrigin", sf_21_18 },
    { "SteamAPI_ISteamController_GetStringForXboxOrigin", sf_21_29 },
    { "SteamAPI_ISteamController_Init", sf_21_0 },
    { "SteamAPI_ISteamController_RunFrame", sf_21_2 },
    { "SteamAPI_ISteamController_SetLEDColor", sf_21_24 },
    { "SteamAPI_ISteamController_ShowBindingPanel", sf_21_25 },
    { "SteamAPI_ISteamController_Shutdown", sf_21_1 },
    { "SteamAPI_ISteamController_StopAnalogActionMomentum", sf_21_19 },
    { "SteamAPI_ISteamController_TranslateActionOrigin", sf_21_32 },
    { "SteamAPI_ISteamController_TriggerHapticPulse", sf_21_21 },
    { "SteamAPI_ISteamController_TriggerRepeatedHapticPulse", sf_21_22 },
    { "SteamAPI_ISteamController_TriggerVibration", sf_21_23 },
    { "SteamAPI_ISteamFriends_ActivateGameOverlay", sf_2_28 },
    { "SteamAPI_ISteamFriends_ActivateGameOverlayInviteDialog", sf_2_33 },
    { "SteamAPI_ISteamFriends_ActivateGameOverlayInviteDialogConnectString", sf_2_75 },
    { "SteamAPI_ISteamFriends_ActivateGameOverlayRemotePlayTogetherInviteDialog", sf_2_73 },
    { "SteamAPI_ISteamFriends_ActivateGameOverlayToStore", sf_2_31 },
    { "SteamAPI_ISteamFriends_ActivateGameOverlayToUser", sf_2_29 },
    { "SteamAPI_ISteamFriends_ActivateGameOverlayToWebPage", sf_2_30 },
    { "SteamAPI_ISteamFriends_BHasEquippedProfileItem", sf_2_77 },
    { "SteamAPI_ISteamFriends_ClearRichPresence", sf_2_44 },
    { "SteamAPI_ISteamFriends_CloseClanChatWindowInSteam", sf_2_63 },
    { "SteamAPI_ISteamFriends_DownloadClanActivityCounts", sf_2_23 },
    { "SteamAPI_ISteamFriends_EnumerateFollowingList", sf_2_69 },
    { "SteamAPI_ISteamFriends_GetChatMemberByIndex", sf_2_57 },
    { "SteamAPI_ISteamFriends_GetClanActivityCounts", sf_2_22 },
    { "SteamAPI_ISteamFriends_GetClanByIndex", sf_2_19 },
    { "SteamAPI_ISteamFriends_GetClanChatMemberCount", sf_2_56 },
    { "SteamAPI_ISteamFriends_GetClanChatMessage", sf_2_59 },
    { "SteamAPI_ISteamFriends_GetClanCount", sf_2_18 },
    { "SteamAPI_ISteamFriends_GetClanName", sf_2_20 },
    { "SteamAPI_ISteamFriends_GetClanOfficerByIndex", sf_2_41 },
    { "SteamAPI_ISteamFriends_GetClanOfficerCount", sf_2_40 },
    { "SteamAPI_ISteamFriends_GetClanOwner", sf_2_39 },
    { "SteamAPI_ISteamFriends_GetClanTag", sf_2_21 },
    { "SteamAPI_ISteamFriends_GetCoplayFriend", sf_2_51 },
    { "SteamAPI_ISteamFriends_GetCoplayFriendCount", sf_2_50 },
    { "SteamAPI_ISteamFriends_GetFollowerCount", sf_2_67 },
    { "SteamAPI_ISteamFriends_GetFriendByIndex", sf_2_4 },
    { "SteamAPI_ISteamFriends_GetFriendCoplayGame", sf_2_53 },
    { "SteamAPI_ISteamFriends_GetFriendCoplayTime", sf_2_52 },
    { "SteamAPI_ISteamFriends_GetFriendCount", sf_2_3 },
    { "SteamAPI_ISteamFriends_GetFriendCountFromSource", sf_2_24 },
    { "SteamAPI_ISteamFriends_GetFriendFromSourceByIndex", sf_2_25 },
    { "SteamAPI_ISteamFriends_GetFriendGamePlayed", sf_2_8 },
    { "SteamAPI_ISteamFriends_GetFriendMessage", sf_2_66 },
    { "SteamAPI_ISteamFriends_GetFriendPersonaName", sf_2_7 },
    { "SteamAPI_ISteamFriends_GetFriendPersonaNameHistory", sf_2_9 },
    { "SteamAPI_ISteamFriends_GetFriendPersonaState", sf_2_6 },
    { "SteamAPI_ISteamFriends_GetFriendRelationship", sf_2_5 },
    { "SteamAPI_ISteamFriends_GetFriendRichPresence", sf_2_45 },
    { "SteamAPI_ISteamFriends_GetFriendRichPresenceKeyByIndex", sf_2_47 },
    { "SteamAPI_ISteamFriends_GetFriendRichPresenceKeyCount", sf_2_46 },
    { "SteamAPI_ISteamFriends_GetFriendSteamLevel", sf_2_10 },
    { "SteamAPI_ISteamFriends_GetFriendsGroupCount", sf_2_12 },
    { "SteamAPI_ISteamFriends_GetFriendsGroupIDByIndex", sf_2_13 },
    { "SteamAPI_ISteamFriends_GetFriendsGroupMembersCount", sf_2_15 },
    { "SteamAPI_ISteamFriends_GetFriendsGroupMembersList", sf_2_16 },
    { "SteamAPI_ISteamFriends_GetFriendsGroupName", sf_2_14 },
    { "SteamAPI_ISteamFriends_GetLargeFriendAvatar", sf_2_36 },
    { "SteamAPI_ISteamFriends_GetMediumFriendAvatar", sf_2_35 },
    { "SteamAPI_ISteamFriends_GetNumChatsWithUnreadPriorityMessages", sf_2_72 },
    { "SteamAPI_ISteamFriends_GetPersonaName", sf_2_0 },
    { "SteamAPI_ISteamFriends_GetPersonaState", sf_2_2 },
    { "SteamAPI_ISteamFriends_GetPlayerNickname", sf_2_11 },
    { "SteamAPI_ISteamFriends_GetProfileItemPropertyString", sf_2_78 },
    { "SteamAPI_ISteamFriends_GetProfileItemPropertyUint", sf_2_79 },
    { "SteamAPI_ISteamFriends_GetSmallFriendAvatar", sf_2_34 },
    { "SteamAPI_ISteamFriends_GetUserRestrictions", sf_2_42 },
    { "SteamAPI_ISteamFriends_HasFriend", sf_2_17 },
    { "SteamAPI_ISteamFriends_InviteUserToGame", sf_2_49 },
    { "SteamAPI_ISteamFriends_IsClanChatAdmin", sf_2_60 },
    { "SteamAPI_ISteamFriends_IsClanChatWindowOpenInSteam", sf_2_61 },
    { "SteamAPI_ISteamFriends_IsClanOfficialGameGroup", sf_2_71 },
    { "SteamAPI_ISteamFriends_IsClanPublic", sf_2_70 },
    { "SteamAPI_ISteamFriends_IsFollowing", sf_2_68 },
    { "SteamAPI_ISteamFriends_IsUserInSource", sf_2_26 },
    { "SteamAPI_ISteamFriends_JoinClanChatRoom", sf_2_54 },
    { "SteamAPI_ISteamFriends_LeaveClanChatRoom", sf_2_55 },
    { "SteamAPI_ISteamFriends_OpenClanChatWindowInSteam", sf_2_62 },
    { "SteamAPI_ISteamFriends_RegisterProtocolInOverlayBrowser", sf_2_74 },
    { "SteamAPI_ISteamFriends_ReplyToFriendMessage", sf_2_65 },
    { "SteamAPI_ISteamFriends_RequestClanOfficerList", sf_2_38 },
    { "SteamAPI_ISteamFriends_RequestEquippedProfileItems", sf_2_76 },
    { "SteamAPI_ISteamFriends_RequestFriendRichPresence", sf_2_48 },
    { "SteamAPI_ISteamFriends_RequestUserInformation", sf_2_37 },
    { "SteamAPI_ISteamFriends_SendClanChatMessage", sf_2_58 },
    { "SteamAPI_ISteamFriends_SetInGameVoiceSpeaking", sf_2_27 },
    { "SteamAPI_ISteamFriends_SetListenForFriendsMessages", sf_2_64 },
    { "SteamAPI_ISteamFriends_SetPersonaName", sf_2_1 },
    { "SteamAPI_ISteamFriends_SetPlayedWith", sf_2_32 },
    { "SteamAPI_ISteamFriends_SetRichPresence", sf_2_43 },
    { "SteamAPI_ISteamGameSearch_AcceptGame", sf_10_3 },
    { "SteamAPI_ISteamGameSearch_AddGameSearchParams", sf_10_0 },
    { "SteamAPI_ISteamGameSearch_CancelRequestPlayersForGame", sf_10_11 },
    { "SteamAPI_ISteamGameSearch_DeclineGame", sf_10_4 },
    { "SteamAPI_ISteamGameSearch_EndGame", sf_10_13 },
    { "SteamAPI_ISteamGameSearch_EndGameSearch", sf_10_6 },
    { "SteamAPI_ISteamGameSearch_HostConfirmGameStart", sf_10_10 },
    { "SteamAPI_ISteamGameSearch_RequestPlayersForGame", sf_10_9 },
    { "SteamAPI_ISteamGameSearch_RetrieveConnectionDetails", sf_10_5 },
    { "SteamAPI_ISteamGameSearch_SearchForGameSolo", sf_10_2 },
    { "SteamAPI_ISteamGameSearch_SearchForGameWithLobby", sf_10_1 },
    { "SteamAPI_ISteamGameSearch_SetConnectionDetails", sf_10_8 },
    { "SteamAPI_ISteamGameSearch_SetGameHostParams", sf_10_7 },
    { "SteamAPI_ISteamGameSearch_SubmitPlayerResult", sf_10_12 },
    { "SteamAPI_ISteamGameServerStats_ClearUserAchievement", sf_33_8 },
    { "SteamAPI_ISteamGameServerStats_GetUserAchievement", sf_33_3 },
    { "SteamAPI_ISteamGameServerStats_GetUserStatFloat", sf_33_2 },
    { "SteamAPI_ISteamGameServerStats_GetUserStatInt32", sf_33_1 },
    { "SteamAPI_ISteamGameServerStats_RequestUserStats", sf_33_0 },
    { "SteamAPI_ISteamGameServerStats_SetUserAchievement", sf_33_7 },
    { "SteamAPI_ISteamGameServerStats_SetUserStatFloat", sf_33_5 },
    { "SteamAPI_ISteamGameServerStats_SetUserStatInt32", sf_33_4 },
    { "SteamAPI_ISteamGameServerStats_StoreUserStats", sf_33_9 },
    { "SteamAPI_ISteamGameServerStats_UpdateUserAvgRateStat", sf_33_6 },
    { "SteamAPI_ISteamGameServer_AssociateWithClan", sf_32_36 },
    { "SteamAPI_ISteamGameServer_BLoggedOn", sf_32_8 },
    { "SteamAPI_ISteamGameServer_BSecure", sf_32_9 },
    { "SteamAPI_ISteamGameServer_BUpdateUserData", sf_32_41 },
    { "SteamAPI_ISteamGameServer_BeginAuthSession", sf_32_26 },
    { "SteamAPI_ISteamGameServer_CancelAuthTicket", sf_32_28 },
    { "SteamAPI_ISteamGameServer_ClearAllKeyValues", sf_32_19 },
    { "SteamAPI_ISteamGameServer_ComputeNewPlayerCompatibility", sf_32_37 },
    { "SteamAPI_ISteamGameServer_CreateUnauthenticatedUserConnection", sf_32_39 },
    { "SteamAPI_ISteamGameServer_EndAuthSession", sf_32_27 },
    { "SteamAPI_ISteamGameServer_GetAuthSessionTicket", sf_32_25 },
    { "SteamAPI_ISteamGameServer_GetGameplayStats", sf_32_31 },
    { "SteamAPI_ISteamGameServer_GetNextOutgoingPacket", sf_32_35 },
    { "SteamAPI_ISteamGameServer_GetPublicIP", sf_32_33 },
    { "SteamAPI_ISteamGameServer_GetServerReputation", sf_32_32 },
    { "SteamAPI_ISteamGameServer_GetSteamID", sf_32_10 },
    { "SteamAPI_ISteamGameServer_HandleIncomingPacket", sf_32_34 },
    { "SteamAPI_ISteamGameServer_LogOff", sf_32_7 },
    { "SteamAPI_ISteamGameServer_LogOn", sf_32_5 },
    { "SteamAPI_ISteamGameServer_LogOnAnonymous", sf_32_6 },
    { "SteamAPI_ISteamGameServer_RequestUserGroupStatus", sf_32_30 },
    { "SteamAPI_ISteamGameServer_SendUserConnectAndAuthenticate_DEPRECATED", sf_32_38 },
    { "SteamAPI_ISteamGameServer_SendUserDisconnect_DEPRECATED", sf_32_40 },
    { "SteamAPI_ISteamGameServer_SetAdvertiseServerActive", sf_32_24 },
    { "SteamAPI_ISteamGameServer_SetBotPlayerCount", sf_32_13 },
    { "SteamAPI_ISteamGameServer_SetDedicatedServer", sf_32_4 },
    { "SteamAPI_ISteamGameServer_SetGameData", sf_32_22 },
    { "SteamAPI_ISteamGameServer_SetGameDescription", sf_32_2 },
    { "SteamAPI_ISteamGameServer_SetGameTags", sf_32_21 },
    { "SteamAPI_ISteamGameServer_SetKeyValue", sf_32_20 },
    { "SteamAPI_ISteamGameServer_SetMapName", sf_32_15 },
    { "SteamAPI_ISteamGameServer_SetMaxPlayerCount", sf_32_12 },
    { "SteamAPI_ISteamGameServer_SetModDir", sf_32_3 },
    { "SteamAPI_ISteamGameServer_SetPasswordProtected", sf_32_16 },
    { "SteamAPI_ISteamGameServer_SetProduct", sf_32_1 },
    { "SteamAPI_ISteamGameServer_SetRegion", sf_32_23 },
    { "SteamAPI_ISteamGameServer_SetServerName", sf_32_14 },
    { "SteamAPI_ISteamGameServer_SetSpectatorPort", sf_32_17 },
    { "SteamAPI_ISteamGameServer_SetSpectatorServerName", sf_32_18 },
    { "SteamAPI_ISteamGameServer_UserHasLicenseForApp", sf_32_29 },
    { "SteamAPI_ISteamGameServer_WasRestartRequested", sf_32_11 },
    { "SteamAPI_ISteamHTMLSurface_AddHeader", sf_24_12 },
    { "SteamAPI_ISteamHTMLSurface_AllowStartRequest", sf_24_36 },
    { "SteamAPI_ISteamHTMLSurface_CopyToClipboard", sf_24_26 },
    { "SteamAPI_ISteamHTMLSurface_CreateBrowser", sf_24_4 },
    { "SteamAPI_ISteamHTMLSurface_ExecuteJavascript", sf_24_13 },
    { "SteamAPI_ISteamHTMLSurface_FileLoadDialogResponse", sf_24_38 },
    { "SteamAPI_ISteamHTMLSurface_Find", sf_24_28 },
    { "SteamAPI_ISteamHTMLSurface_GetLinkAtPosition", sf_24_30 },
    { "SteamAPI_ISteamHTMLSurface_GoBack", sf_24_10 },
    { "SteamAPI_ISteamHTMLSurface_GoForward", sf_24_11 },
    { "SteamAPI_ISteamHTMLSurface_Init", sf_24_2 },
    { "SteamAPI_ISteamHTMLSurface_JSDialogResponse", sf_24_37 },
    { "SteamAPI_ISteamHTMLSurface_KeyChar", sf_24_21 },
    { "SteamAPI_ISteamHTMLSurface_KeyDown", sf_24_19 },
    { "SteamAPI_ISteamHTMLSurface_KeyUp", sf_24_20 },
    { "SteamAPI_ISteamHTMLSurface_LoadURL", sf_24_6 },
    { "SteamAPI_ISteamHTMLSurface_MouseDoubleClick", sf_24_16 },
    { "SteamAPI_ISteamHTMLSurface_MouseDown", sf_24_15 },
    { "SteamAPI_ISteamHTMLSurface_MouseMove", sf_24_17 },
    { "SteamAPI_ISteamHTMLSurface_MouseUp", sf_24_14 },
    { "SteamAPI_ISteamHTMLSurface_MouseWheel", sf_24_18 },
    { "SteamAPI_ISteamHTMLSurface_OpenDeveloperTools", sf_24_35 },
    { "SteamAPI_ISteamHTMLSurface_PasteFromClipboard", sf_24_27 },
    { "SteamAPI_ISteamHTMLSurface_Reload", sf_24_9 },
    { "SteamAPI_ISteamHTMLSurface_RemoveBrowser", sf_24_5 },
    { "SteamAPI_ISteamHTMLSurface_SetBackgroundMode", sf_24_33 },
    { "SteamAPI_ISteamHTMLSurface_SetCookie", sf_24_31 },
    { "SteamAPI_ISteamHTMLSurface_SetDPIScalingFactor", sf_24_34 },
    { "SteamAPI_ISteamHTMLSurface_SetHorizontalScroll", sf_24_22 },
    { "SteamAPI_ISteamHTMLSurface_SetKeyFocus", sf_24_24 },
    { "SteamAPI_ISteamHTMLSurface_SetPageScaleFactor", sf_24_32 },
    { "SteamAPI_ISteamHTMLSurface_SetSize", sf_24_7 },
    { "SteamAPI_ISteamHTMLSurface_SetVerticalScroll", sf_24_23 },
    { "SteamAPI_ISteamHTMLSurface_Shutdown", sf_24_3 },
    { "SteamAPI_ISteamHTMLSurface_StopFind", sf_24_29 },
    { "SteamAPI_ISteamHTMLSurface_StopLoad", sf_24_8 },
    { "SteamAPI_ISteamHTMLSurface_ViewSource", sf_24_25 },
    { "SteamAPI_ISteamHTTP_CreateCookieContainer", sf_19_17 },
    { "SteamAPI_ISteamHTTP_CreateHTTPRequest", sf_19_0 },
    { "SteamAPI_ISteamHTTP_DeferHTTPRequest", sf_19_7 },
    { "SteamAPI_ISteamHTTP_GetHTTPDownloadProgressPct", sf_19_15 },
    { "SteamAPI_ISteamHTTP_GetHTTPRequestWasTimedOut", sf_19_24 },
    { "SteamAPI_ISteamHTTP_GetHTTPResponseBodyData", sf_19_12 },
    { "SteamAPI_ISteamHTTP_GetHTTPResponseBodySize", sf_19_11 },
    { "SteamAPI_ISteamHTTP_GetHTTPResponseHeaderSize", sf_19_9 },
    { "SteamAPI_ISteamHTTP_GetHTTPResponseHeaderValue", sf_19_10 },
    { "SteamAPI_ISteamHTTP_GetHTTPStreamingResponseBodyData", sf_19_13 },
    { "SteamAPI_ISteamHTTP_PrioritizeHTTPRequest", sf_19_8 },
    { "SteamAPI_ISteamHTTP_ReleaseCookieContainer", sf_19_18 },
    { "SteamAPI_ISteamHTTP_ReleaseHTTPRequest", sf_19_14 },
    { "SteamAPI_ISteamHTTP_SendHTTPRequest", sf_19_5 },
    { "SteamAPI_ISteamHTTP_SendHTTPRequestAndStreamResponse", sf_19_6 },
    { "SteamAPI_ISteamHTTP_SetCookie", sf_19_19 },
    { "SteamAPI_ISteamHTTP_SetHTTPRequestAbsoluteTimeoutMS", sf_19_23 },
    { "SteamAPI_ISteamHTTP_SetHTTPRequestContextValue", sf_19_1 },
    { "SteamAPI_ISteamHTTP_SetHTTPRequestCookieContainer", sf_19_20 },
    { "SteamAPI_ISteamHTTP_SetHTTPRequestGetOrPostParameter", sf_19_4 },
    { "SteamAPI_ISteamHTTP_SetHTTPRequestHeaderValue", sf_19_3 },
    { "SteamAPI_ISteamHTTP_SetHTTPRequestNetworkActivityTimeout", sf_19_2 },
    { "SteamAPI_ISteamHTTP_SetHTTPRequestRawPostBody", sf_19_16 },
    { "SteamAPI_ISteamHTTP_SetHTTPRequestRequiresVerifiedCertificate", sf_19_22 },
    { "SteamAPI_ISteamHTTP_SetHTTPRequestUserAgentInfo", sf_19_21 },
    { "SteamAPI_ISteamInput_ActivateActionSet", sf_20_10 },
    { "SteamAPI_ISteamInput_ActivateActionSetLayer", sf_20_12 },
    { "SteamAPI_ISteamInput_BNewDataAvailable", sf_20_5 },
    { "SteamAPI_ISteamInput_BWaitForData", sf_20_4 },
    { "SteamAPI_ISteamInput_DeactivateActionSetLayer", sf_20_13 },
    { "SteamAPI_ISteamInput_DeactivateAllActionSetLayers", sf_20_14 },
    { "SteamAPI_ISteamInput_EnableActionEventCallbacks", sf_20_8 },
    { "SteamAPI_ISteamInput_EnableDeviceCallbacks", sf_20_7 },
    { "SteamAPI_ISteamInput_GetActionOriginFromXboxOrigin", sf_20_42 },
    { "SteamAPI_ISteamInput_GetActionSetHandle", sf_20_9 },
    { "SteamAPI_ISteamInput_GetActiveActionSetLayers", sf_20_15 },
    { "SteamAPI_ISteamInput_GetAnalogActionData", sf_20_21 },
    { "SteamAPI_ISteamInput_GetAnalogActionHandle", sf_20_20 },
    { "SteamAPI_ISteamInput_GetAnalogActionOrigins", sf_20_22 },
    { "SteamAPI_ISteamInput_GetConnectedControllers", sf_20_6 },
    { "SteamAPI_ISteamInput_GetControllerForGamepadIndex", sf_20_38 },
    { "SteamAPI_ISteamInput_GetCurrentActionSet", sf_20_11 },
    { "SteamAPI_ISteamInput_GetDeviceBindingRevision", sf_20_44 },
    { "SteamAPI_ISteamInput_GetDigitalActionData", sf_20_17 },
    { "SteamAPI_ISteamInput_GetDigitalActionHandle", sf_20_16 },
    { "SteamAPI_ISteamInput_GetDigitalActionOrigins", sf_20_18 },
    { "SteamAPI_ISteamInput_GetGamepadIndexForController", sf_20_39 },
    { "SteamAPI_ISteamInput_GetGlyphForActionOrigin_Legacy", sf_20_25 },
    { "SteamAPI_ISteamInput_GetGlyphForXboxOrigin", sf_20_41 },
    { "SteamAPI_ISteamInput_GetGlyphPNGForActionOrigin", sf_20_23 },
    { "SteamAPI_ISteamInput_GetGlyphSVGForActionOrigin", sf_20_24 },
    { "SteamAPI_ISteamInput_GetInputTypeForHandle", sf_20_37 },
    { "SteamAPI_ISteamInput_GetMotionData", sf_20_29 },
    { "SteamAPI_ISteamInput_GetRemotePlaySessionID", sf_20_45 },
    { "SteamAPI_ISteamInput_GetSessionInputConfigurationSettings", sf_20_46 },
    { "SteamAPI_ISteamInput_GetStringForActionOrigin", sf_20_26 },
    { "SteamAPI_ISteamInput_GetStringForAnalogActionName", sf_20_27 },
    { "SteamAPI_ISteamInput_GetStringForDigitalActionName", sf_20_19 },
    { "SteamAPI_ISteamInput_GetStringForXboxOrigin", sf_20_40 },
    { "SteamAPI_ISteamInput_Init", sf_20_0 },
    { "SteamAPI_ISteamInput_Legacy_TriggerHapticPulse", sf_20_34 },
    { "SteamAPI_ISteamInput_Legacy_TriggerRepeatedHapticPulse", sf_20_35 },
    { "SteamAPI_ISteamInput_RunFrame", sf_20_3 },
    { "SteamAPI_ISteamInput_SetDualSenseTriggerEffect", sf_20_47 },
    { "SteamAPI_ISteamInput_SetInputActionManifestFilePath", sf_20_2 },
    { "SteamAPI_ISteamInput_SetLEDColor", sf_20_33 },
    { "SteamAPI_ISteamInput_ShowBindingPanel", sf_20_36 },
    { "SteamAPI_ISteamInput_Shutdown", sf_20_1 },
    { "SteamAPI_ISteamInput_StopAnalogActionMomentum", sf_20_28 },
    { "SteamAPI_ISteamInput_TranslateActionOrigin", sf_20_43 },
    { "SteamAPI_ISteamInput_TriggerSimpleHapticEvent", sf_20_32 },
    { "SteamAPI_ISteamInput_TriggerVibration", sf_20_30 },
    { "SteamAPI_ISteamInput_TriggerVibrationExtended", sf_20_31 },
    { "SteamAPI_ISteamInventory_AddPromoItem", sf_25_12 },
    { "SteamAPI_ISteamInventory_AddPromoItems", sf_25_13 },
    { "SteamAPI_ISteamInventory_CheckResultSteamID", sf_25_4 },
    { "SteamAPI_ISteamInventory_ConsumeItem", sf_25_14 },
    { "SteamAPI_ISteamInventory_DeserializeResult", sf_25_9 },
    { "SteamAPI_ISteamInventory_DestroyResult", sf_25_5 },
    { "SteamAPI_ISteamInventory_ExchangeItems", sf_25_15 },
    { "SteamAPI_ISteamInventory_GenerateItems", sf_25_10 },
    { "SteamAPI_ISteamInventory_GetAllItems", sf_25_6 },
    { "SteamAPI_ISteamInventory_GetEligiblePromoItemDefinitionIDs", sf_25_24 },
    { "SteamAPI_ISteamInventory_GetItemDefinitionIDs", sf_25_21 },
    { "SteamAPI_ISteamInventory_GetItemDefinitionProperty", sf_25_22 },
    { "SteamAPI_ISteamInventory_GetItemPrice", sf_25_29 },
    { "SteamAPI_ISteamInventory_GetItemsByID", sf_25_7 },
    { "SteamAPI_ISteamInventory_GetItemsWithPrices", sf_25_28 },
    { "SteamAPI_ISteamInventory_GetNumItemsWithPrices", sf_25_27 },
    { "SteamAPI_ISteamInventory_GetResultItemProperty", sf_25_2 },
    { "SteamAPI_ISteamInventory_GetResultItems", sf_25_1 },
    { "SteamAPI_ISteamInventory_GetResultStatus", sf_25_0 },
    { "SteamAPI_ISteamInventory_GetResultTimestamp", sf_25_3 },
    { "SteamAPI_ISteamInventory_GrantPromoItems", sf_25_11 },
    { "SteamAPI_ISteamInventory_InspectItem", sf_25_37 },
    { "SteamAPI_ISteamInventory_LoadItemDefinitions", sf_25_20 },
    { "SteamAPI_ISteamInventory_RemoveProperty", sf_25_31 },
    { "SteamAPI_ISteamInventory_RequestEligiblePromoItemDefinitionsIDs", sf_25_23 },
    { "SteamAPI_ISteamInventory_RequestPrices", sf_25_26 },
    { "SteamAPI_ISteamInventory_SendItemDropHeartbeat", sf_25_17 },
    { "SteamAPI_ISteamInventory_SerializeResult", sf_25_8 },
    { "SteamAPI_ISteamInventory_SetPropertyBool", sf_25_33 },
    { "SteamAPI_ISteamInventory_SetPropertyFloat", sf_25_35 },
    { "SteamAPI_ISteamInventory_SetPropertyInt64", sf_25_34 },
    { "SteamAPI_ISteamInventory_SetPropertyString", sf_25_32 },
    { "SteamAPI_ISteamInventory_StartPurchase", sf_25_25 },
    { "SteamAPI_ISteamInventory_StartUpdateProperties", sf_25_30 },
    { "SteamAPI_ISteamInventory_SubmitUpdateProperties", sf_25_36 },
    { "SteamAPI_ISteamInventory_TradeItems", sf_25_19 },
    { "SteamAPI_ISteamInventory_TransferItemQuantity", sf_25_16 },
    { "SteamAPI_ISteamInventory_TriggerItemDrop", sf_25_18 },
    { "SteamAPI_ISteamMatchmakingServers_CancelQuery", sf_9_8 },
    { "SteamAPI_ISteamMatchmakingServers_CancelServerQuery", sf_9_16 },
    { "SteamAPI_ISteamMatchmakingServers_GetServerCount", sf_9_11 },
    { "SteamAPI_ISteamMatchmakingServers_GetServerDetails", sf_9_7 },
    { "SteamAPI_ISteamMatchmakingServers_IsRefreshing", sf_9_10 },
    { "SteamAPI_ISteamMatchmakingServers_PingServer", sf_9_13 },
    { "SteamAPI_ISteamMatchmakingServers_PlayerDetails", sf_9_14 },
    { "SteamAPI_ISteamMatchmakingServers_RefreshQuery", sf_9_9 },
    { "SteamAPI_ISteamMatchmakingServers_RefreshServer", sf_9_12 },
    { "SteamAPI_ISteamMatchmakingServers_ReleaseRequest", sf_9_6 },
    { "SteamAPI_ISteamMatchmakingServers_RequestFavoritesServerList", sf_9_3 },
    { "SteamAPI_ISteamMatchmakingServers_RequestFriendsServerList", sf_9_2 },
    { "SteamAPI_ISteamMatchmakingServers_RequestHistoryServerList", sf_9_4 },
    { "SteamAPI_ISteamMatchmakingServers_RequestInternetServerList", sf_9_0 },
    { "SteamAPI_ISteamMatchmakingServers_RequestLANServerList", sf_9_1 },
    { "SteamAPI_ISteamMatchmakingServers_RequestSpectatorServerList", sf_9_5 },
    { "SteamAPI_ISteamMatchmakingServers_ServerRules", sf_9_15 },
    { "SteamAPI_ISteamMatchmaking_AddFavoriteGame", sf_4_2 },
    { "SteamAPI_ISteamMatchmaking_AddRequestLobbyListCompatibleMembersFilter", sf_4_11 },
    { "SteamAPI_ISteamMatchmaking_AddRequestLobbyListDistanceFilter", sf_4_9 },
    { "SteamAPI_ISteamMatchmaking_AddRequestLobbyListFilterSlotsAvailable", sf_4_8 },
    { "SteamAPI_ISteamMatchmaking_AddRequestLobbyListNearValueFilter", sf_4_7 },
    { "SteamAPI_ISteamMatchmaking_AddRequestLobbyListNumericalFilter", sf_4_6 },
    { "SteamAPI_ISteamMatchmaking_AddRequestLobbyListResultCountFilter", sf_4_10 },
    { "SteamAPI_ISteamMatchmaking_AddRequestLobbyListStringFilter", sf_4_5 },
    { "SteamAPI_ISteamMatchmaking_CreateLobby", sf_4_13 },
    { "SteamAPI_ISteamMatchmaking_DeleteLobbyData", sf_4_23 },
    { "SteamAPI_ISteamMatchmaking_GetFavoriteGame", sf_4_1 },
    { "SteamAPI_ISteamMatchmaking_GetFavoriteGameCount", sf_4_0 },
    { "SteamAPI_ISteamMatchmaking_GetLobbyByIndex", sf_4_12 },
    { "SteamAPI_ISteamMatchmaking_GetLobbyChatEntry", sf_4_27 },
    { "SteamAPI_ISteamMatchmaking_GetLobbyData", sf_4_19 },
    { "SteamAPI_ISteamMatchmaking_GetLobbyDataByIndex", sf_4_22 },
    { "SteamAPI_ISteamMatchmaking_GetLobbyDataCount", sf_4_21 },
    { "SteamAPI_ISteamMatchmaking_GetLobbyGameServer", sf_4_30 },
    { "SteamAPI_ISteamMatchmaking_GetLobbyMemberByIndex", sf_4_18 },
    { "SteamAPI_ISteamMatchmaking_GetLobbyMemberData", sf_4_24 },
    { "SteamAPI_ISteamMatchmaking_GetLobbyMemberLimit", sf_4_32 },
    { "SteamAPI_ISteamMatchmaking_GetLobbyOwner", sf_4_35 },
    { "SteamAPI_ISteamMatchmaking_GetNumLobbyMembers", sf_4_17 },
    { "SteamAPI_ISteamMatchmaking_InviteUserToLobby", sf_4_16 },
    { "SteamAPI_ISteamMatchmaking_JoinLobby", sf_4_14 },
    { "SteamAPI_ISteamMatchmaking_LeaveLobby", sf_4_15 },
    { "SteamAPI_ISteamMatchmaking_RemoveFavoriteGame", sf_4_3 },
    { "SteamAPI_ISteamMatchmaking_RequestLobbyData", sf_4_28 },
    { "SteamAPI_ISteamMatchmaking_RequestLobbyList", sf_4_4 },
    { "SteamAPI_ISteamMatchmaking_SendLobbyChatMsg", sf_4_26 },
    { "SteamAPI_ISteamMatchmaking_SetLinkedLobby", sf_4_37 },
    { "SteamAPI_ISteamMatchmaking_SetLobbyData", sf_4_20 },
    { "SteamAPI_ISteamMatchmaking_SetLobbyGameServer", sf_4_29 },
    { "SteamAPI_ISteamMatchmaking_SetLobbyJoinable", sf_4_34 },
    { "SteamAPI_ISteamMatchmaking_SetLobbyMemberData", sf_4_25 },
    { "SteamAPI_ISteamMatchmaking_SetLobbyMemberLimit", sf_4_31 },
    { "SteamAPI_ISteamMatchmaking_SetLobbyOwner", sf_4_36 },
    { "SteamAPI_ISteamMatchmaking_SetLobbyType", sf_4_33 },
    { "SteamAPI_ISteamMusicRemote_BActivationSuccess", sf_18_3 },
    { "SteamAPI_ISteamMusicRemote_BIsCurrentMusicRemote", sf_18_2 },
    { "SteamAPI_ISteamMusicRemote_CurrentEntryDidChange", sf_18_21 },
    { "SteamAPI_ISteamMusicRemote_CurrentEntryIsAvailable", sf_18_17 },
    { "SteamAPI_ISteamMusicRemote_CurrentEntryWillChange", sf_18_16 },
    { "SteamAPI_ISteamMusicRemote_DeregisterSteamMusicRemote", sf_18_1 },
    { "SteamAPI_ISteamMusicRemote_EnableLooped", sf_18_9 },
    { "SteamAPI_ISteamMusicRemote_EnablePlayNext", sf_18_7 },
    { "SteamAPI_ISteamMusicRemote_EnablePlayPrevious", sf_18_6 },
    { "SteamAPI_ISteamMusicRemote_EnablePlaylists", sf_18_11 },
    { "SteamAPI_ISteamMusicRemote_EnableQueue", sf_18_10 },
    { "SteamAPI_ISteamMusicRemote_EnableShuffled", sf_18_8 },
    { "SteamAPI_ISteamMusicRemote_PlaylistDidChange", sf_18_31 },
    { "SteamAPI_ISteamMusicRemote_PlaylistWillChange", sf_18_27 },
    { "SteamAPI_ISteamMusicRemote_QueueDidChange", sf_18_26 },
    { "SteamAPI_ISteamMusicRemote_QueueWillChange", sf_18_22 },
    { "SteamAPI_ISteamMusicRemote_RegisterSteamMusicRemote", sf_18_0 },
    { "SteamAPI_ISteamMusicRemote_ResetPlaylistEntries", sf_18_28 },
    { "SteamAPI_ISteamMusicRemote_ResetQueueEntries", sf_18_23 },
    { "SteamAPI_ISteamMusicRemote_SetCurrentPlaylistEntry", sf_18_30 },
    { "SteamAPI_ISteamMusicRemote_SetCurrentQueueEntry", sf_18_25 },
    { "SteamAPI_ISteamMusicRemote_SetDisplayName", sf_18_4 },
    { "SteamAPI_ISteamMusicRemote_SetPNGIcon_64x64", sf_18_5 },
    { "SteamAPI_ISteamMusicRemote_SetPlaylistEntry", sf_18_29 },
    { "SteamAPI_ISteamMusicRemote_SetQueueEntry", sf_18_24 },
    { "SteamAPI_ISteamMusicRemote_UpdateCurrentEntryCoverArt", sf_18_20 },
    { "SteamAPI_ISteamMusicRemote_UpdateCurrentEntryElapsedSeconds", sf_18_19 },
    { "SteamAPI_ISteamMusicRemote_UpdateCurrentEntryText", sf_18_18 },
    { "SteamAPI_ISteamMusicRemote_UpdateLooped", sf_18_14 },
    { "SteamAPI_ISteamMusicRemote_UpdatePlaybackStatus", sf_18_12 },
    { "SteamAPI_ISteamMusicRemote_UpdateShuffled", sf_18_13 },
    { "SteamAPI_ISteamMusicRemote_UpdateVolume", sf_18_15 },
    { "SteamAPI_ISteamMusic_BIsEnabled", sf_17_0 },
    { "SteamAPI_ISteamMusic_BIsPlaying", sf_17_1 },
    { "SteamAPI_ISteamMusic_GetPlaybackStatus", sf_17_2 },
    { "SteamAPI_ISteamMusic_GetVolume", sf_17_8 },
    { "SteamAPI_ISteamMusic_Pause", sf_17_4 },
    { "SteamAPI_ISteamMusic_Play", sf_17_3 },
    { "SteamAPI_ISteamMusic_PlayNext", sf_17_6 },
    { "SteamAPI_ISteamMusic_PlayPrevious", sf_17_5 },
    { "SteamAPI_ISteamMusic_SetVolume", sf_17_7 },
    { "SteamAPI_ISteamNetworkingFakeUDPPort_DestroyFakeUDPPort", sf_34_0 },
    { "SteamAPI_ISteamNetworkingFakeUDPPort_ReceiveMessages", sf_34_2 },
    { "SteamAPI_ISteamNetworkingFakeUDPPort_ScheduleCleanup", sf_34_3 },
    { "SteamAPI_ISteamNetworkingFakeUDPPort_SendMessageToFakeIP", sf_34_1 },
    { "SteamAPI_ISteamNetworkingMessages_AcceptSessionWithUser", sf_29_2 },
    { "SteamAPI_ISteamNetworkingMessages_CloseChannelWithUser", sf_29_4 },
    { "SteamAPI_ISteamNetworkingMessages_CloseSessionWithUser", sf_29_3 },
    { "SteamAPI_ISteamNetworkingMessages_GetSessionConnectionInfo", sf_29_5 },
    { "SteamAPI_ISteamNetworkingMessages_ReceiveMessagesOnChannel", sf_29_1 },
    { "SteamAPI_ISteamNetworkingMessages_SendMessageToUser", sf_29_0 },
    { "SteamAPI_ISteamNetworkingSockets_AcceptConnection", sf_30_4 },
    { "SteamAPI_ISteamNetworkingSockets_BeginAsyncRequestFakeIP", sf_30_42 },
    { "SteamAPI_ISteamNetworkingSockets_CloseConnection", sf_30_5 },
    { "SteamAPI_ISteamNetworkingSockets_CloseListenSocket", sf_30_6 },
    { "SteamAPI_ISteamNetworkingSockets_ConfigureConnectionLanes", sf_30_20 },
    { "SteamAPI_ISteamNetworkingSockets_ConnectByIPAddress", sf_30_1 },
    { "SteamAPI_ISteamNetworkingSockets_ConnectP2P", sf_30_3 },
    { "SteamAPI_ISteamNetworkingSockets_ConnectP2PCustomSignaling", sf_30_36 },
    { "SteamAPI_ISteamNetworkingSockets_ConnectToHostedDedicatedServer", sf_30_30 },
    { "SteamAPI_ISteamNetworkingSockets_CreateFakeUDPPort", sf_30_46 },
    { "SteamAPI_ISteamNetworkingSockets_CreateHostedDedicatedServerListenSocket", sf_30_34 },
    { "SteamAPI_ISteamNetworkingSockets_CreateListenSocketIP", sf_30_0 },
    { "SteamAPI_ISteamNetworkingSockets_CreateListenSocketP2P", sf_30_2 },
    { "SteamAPI_ISteamNetworkingSockets_CreateListenSocketP2PFakeIP", sf_30_44 },
    { "SteamAPI_ISteamNetworkingSockets_CreatePollGroup", sf_30_24 },
    { "SteamAPI_ISteamNetworkingSockets_CreateSocketPair", sf_30_19 },
    { "SteamAPI_ISteamNetworkingSockets_DestroyPollGroup", sf_30_25 },
    { "SteamAPI_ISteamNetworkingSockets_FindRelayAuthTicketForServer", sf_30_29 },
    { "SteamAPI_ISteamNetworkingSockets_FlushMessagesOnConnection", sf_30_13 },
    { "SteamAPI_ISteamNetworkingSockets_GetAuthenticationStatus", sf_30_23 },
    { "SteamAPI_ISteamNetworkingSockets_GetCertificateRequest", sf_30_38 },
    { "SteamAPI_ISteamNetworkingSockets_GetConnectionInfo", sf_30_15 },
    { "SteamAPI_ISteamNetworkingSockets_GetConnectionName", sf_30_10 },
    { "SteamAPI_ISteamNetworkingSockets_GetConnectionRealTimeStatus", sf_30_16 },
    { "SteamAPI_ISteamNetworkingSockets_GetConnectionUserData", sf_30_8 },
    { "SteamAPI_ISteamNetworkingSockets_GetDetailedConnectionStatus", sf_30_17 },
    { "SteamAPI_ISteamNetworkingSockets_GetFakeIP", sf_30_43 },
    { "SteamAPI_ISteamNetworkingSockets_GetGameCoordinatorServerLogin", sf_30_35 },
    { "SteamAPI_ISteamNetworkingSockets_GetHostedDedicatedServerAddress", sf_30_33 },
    { "SteamAPI_ISteamNetworkingSockets_GetHostedDedicatedServerPOPID", sf_30_32 },
    { "SteamAPI_ISteamNetworkingSockets_GetHostedDedicatedServerPort", sf_30_31 },
    { "SteamAPI_ISteamNetworkingSockets_GetIdentity", sf_30_21 },
    { "SteamAPI_ISteamNetworkingSockets_GetListenSocketAddress", sf_30_18 },
    { "SteamAPI_ISteamNetworkingSockets_GetRemoteFakeIPForConnection", sf_30_45 },
    { "SteamAPI_ISteamNetworkingSockets_InitAuthentication", sf_30_22 },
    { "SteamAPI_ISteamNetworkingSockets_ReceiveMessagesOnConnection", sf_30_14 },
    { "SteamAPI_ISteamNetworkingSockets_ReceiveMessagesOnPollGroup", sf_30_27 },
    { "SteamAPI_ISteamNetworkingSockets_ReceivedP2PCustomSignal", sf_30_37 },
    { "SteamAPI_ISteamNetworkingSockets_ReceivedRelayAuthTicket", sf_30_28 },
    { "SteamAPI_ISteamNetworkingSockets_ResetIdentity", sf_30_40 },
    { "SteamAPI_ISteamNetworkingSockets_RunCallbacks", sf_30_41 },
    { "SteamAPI_ISteamNetworkingSockets_SendMessageToConnection", sf_30_11 },
    { "SteamAPI_ISteamNetworkingSockets_SendMessages", sf_30_12 },
    { "SteamAPI_ISteamNetworkingSockets_SetCertificate", sf_30_39 },
    { "SteamAPI_ISteamNetworkingSockets_SetConnectionName", sf_30_9 },
    { "SteamAPI_ISteamNetworkingSockets_SetConnectionPollGroup", sf_30_26 },
    { "SteamAPI_ISteamNetworkingSockets_SetConnectionUserData", sf_30_7 },
    { "SteamAPI_ISteamNetworkingUtils_AllocateMessage", sf_31_0 },
    { "SteamAPI_ISteamNetworkingUtils_CheckPingDataUpToDate", sf_31_7 },
    { "SteamAPI_ISteamNetworkingUtils_ConvertPingLocationToString", sf_31_5 },
    { "SteamAPI_ISteamNetworkingUtils_EstimatePingTimeBetweenTwoLocations", sf_31_3 },
    { "SteamAPI_ISteamNetworkingUtils_EstimatePingTimeFromLocalHost", sf_31_4 },
    { "SteamAPI_ISteamNetworkingUtils_GetConfigValue", sf_31_17 },
    { "SteamAPI_ISteamNetworkingUtils_GetConfigValueInfo", sf_31_18 },
    { "SteamAPI_ISteamNetworkingUtils_GetDirectPingToPOP", sf_31_9 },
    { "SteamAPI_ISteamNetworkingUtils_GetIPv4FakeIPType", sf_31_14 },
    { "SteamAPI_ISteamNetworkingUtils_GetLocalPingLocation", sf_31_2 },
    { "SteamAPI_ISteamNetworkingUtils_GetLocalTimestamp", sf_31_12 },
    { "SteamAPI_ISteamNetworkingUtils_GetPOPCount", sf_31_10 },
    { "SteamAPI_ISteamNetworkingUtils_GetPOPList", sf_31_11 },
    { "SteamAPI_ISteamNetworkingUtils_GetPingToDataCenter", sf_31_8 },
    { "SteamAPI_ISteamNetworkingUtils_GetRealIdentityForFakeIP", sf_31_15 },
    { "SteamAPI_ISteamNetworkingUtils_GetRelayNetworkStatus", sf_31_1 },
    { "SteamAPI_ISteamNetworkingUtils_IterateGenericEditableConfigValues", sf_31_19 },
    { "SteamAPI_ISteamNetworkingUtils_ParsePingLocationString", sf_31_6 },
    { "SteamAPI_ISteamNetworkingUtils_SetConfigValue", sf_31_16 },
    { "SteamAPI_ISteamNetworkingUtils_SetDebugOutputFunction", sf_31_13 },
    { "SteamAPI_ISteamNetworkingUtils_SteamNetworkingIPAddr_GetFakeIPType", sf_31_22 },
    { "SteamAPI_ISteamNetworkingUtils_SteamNetworkingIPAddr_ParseString", sf_31_21 },
    { "SteamAPI_ISteamNetworkingUtils_SteamNetworkingIPAddr_ToString", sf_31_20 },
    { "SteamAPI_ISteamNetworkingUtils_SteamNetworkingIdentity_ParseString", sf_31_24 },
    { "SteamAPI_ISteamNetworkingUtils_SteamNetworkingIdentity_ToString", sf_31_23 },
    { "SteamAPI_ISteamNetworking_AcceptP2PSessionWithUser", sf_15_3 },
    { "SteamAPI_ISteamNetworking_AllowP2PPacketRelay", sf_15_7 },
    { "SteamAPI_ISteamNetworking_CloseP2PChannelWithUser", sf_15_5 },
    { "SteamAPI_ISteamNetworking_CloseP2PSessionWithUser", sf_15_4 },
    { "SteamAPI_ISteamNetworking_CreateConnectionSocket", sf_15_10 },
    { "SteamAPI_ISteamNetworking_CreateListenSocket", sf_15_8 },
    { "SteamAPI_ISteamNetworking_CreateP2PConnectionSocket", sf_15_9 },
    { "SteamAPI_ISteamNetworking_DestroyListenSocket", sf_15_12 },
    { "SteamAPI_ISteamNetworking_DestroySocket", sf_15_11 },
    { "SteamAPI_ISteamNetworking_GetListenSocketInfo", sf_15_19 },
    { "SteamAPI_ISteamNetworking_GetMaxPacketSize", sf_15_21 },
    { "SteamAPI_ISteamNetworking_GetP2PSessionState", sf_15_6 },
    { "SteamAPI_ISteamNetworking_GetSocketConnectionType", sf_15_20 },
    { "SteamAPI_ISteamNetworking_GetSocketInfo", sf_15_18 },
    { "SteamAPI_ISteamNetworking_IsDataAvailable", sf_15_16 },
    { "SteamAPI_ISteamNetworking_IsDataAvailableOnSocket", sf_15_14 },
    { "SteamAPI_ISteamNetworking_IsP2PPacketAvailable", sf_15_1 },
    { "SteamAPI_ISteamNetworking_ReadP2PPacket", sf_15_2 },
    { "SteamAPI_ISteamNetworking_RetrieveData", sf_15_17 },
    { "SteamAPI_ISteamNetworking_RetrieveDataFromSocket", sf_15_15 },
    { "SteamAPI_ISteamNetworking_SendDataOnSocket", sf_15_13 },
    { "SteamAPI_ISteamNetworking_SendP2PPacket", sf_15_0 },
    { "SteamAPI_ISteamParentalSettings_BIsAppBlocked", sf_27_2 },
    { "SteamAPI_ISteamParentalSettings_BIsAppInBlockList", sf_27_3 },
    { "SteamAPI_ISteamParentalSettings_BIsFeatureBlocked", sf_27_4 },
    { "SteamAPI_ISteamParentalSettings_BIsFeatureInBlockList", sf_27_5 },
    { "SteamAPI_ISteamParentalSettings_BIsParentalLockEnabled", sf_27_0 },
    { "SteamAPI_ISteamParentalSettings_BIsParentalLockLocked", sf_27_1 },
    { "SteamAPI_ISteamParties_CancelReservation", sf_11_8 },
    { "SteamAPI_ISteamParties_ChangeNumOpenSlots", sf_11_9 },
    { "SteamAPI_ISteamParties_CreateBeacon", sf_11_6 },
    { "SteamAPI_ISteamParties_DestroyBeacon", sf_11_10 },
    { "SteamAPI_ISteamParties_GetAvailableBeaconLocations", sf_11_5 },
    { "SteamAPI_ISteamParties_GetBeaconByIndex", sf_11_1 },
    { "SteamAPI_ISteamParties_GetBeaconDetails", sf_11_2 },
    { "SteamAPI_ISteamParties_GetBeaconLocationData", sf_11_11 },
    { "SteamAPI_ISteamParties_GetNumActiveBeacons", sf_11_0 },
    { "SteamAPI_ISteamParties_GetNumAvailableBeaconLocations", sf_11_4 },
    { "SteamAPI_ISteamParties_JoinParty", sf_11_3 },
    { "SteamAPI_ISteamParties_OnReservationCompleted", sf_11_7 },
    { "SteamAPI_ISteamRemotePlay_BGetSessionClientResolution", sf_28_5 },
    { "SteamAPI_ISteamRemotePlay_BSendRemotePlayTogetherInvite", sf_28_6 },
    { "SteamAPI_ISteamRemotePlay_GetSessionClientFormFactor", sf_28_4 },
    { "SteamAPI_ISteamRemotePlay_GetSessionClientName", sf_28_3 },
    { "SteamAPI_ISteamRemotePlay_GetSessionCount", sf_28_0 },
    { "SteamAPI_ISteamRemotePlay_GetSessionID", sf_28_1 },
    { "SteamAPI_ISteamRemotePlay_GetSessionSteamID", sf_28_2 },
    { "SteamAPI_ISteamRemoteStorage_BeginFileWriteBatch", sf_12_57 },
    { "SteamAPI_ISteamRemoteStorage_CommitPublishedFileUpdate", sf_12_38 },
    { "SteamAPI_ISteamRemoteStorage_CreatePublishedFileUpdateRequest", sf_12_31 },
    { "SteamAPI_ISteamRemoteStorage_DeletePublishedFile", sf_12_40 },
    { "SteamAPI_ISteamRemoteStorage_EndFileWriteBatch", sf_12_58 },
    { "SteamAPI_ISteamRemoteStorage_EnumeratePublishedFilesByUserAction", sf_12_52 },
    { "SteamAPI_ISteamRemoteStorage_EnumeratePublishedWorkshopFiles", sf_12_53 },
    { "SteamAPI_ISteamRemoteStorage_EnumerateUserPublishedFiles", sf_12_41 },
    { "SteamAPI_ISteamRemoteStorage_EnumerateUserSharedWorkshopFiles", sf_12_49 },
    { "SteamAPI_ISteamRemoteStorage_EnumerateUserSubscribedFiles", sf_12_43 },
    { "SteamAPI_ISteamRemoteStorage_FileDelete", sf_12_6 },
    { "SteamAPI_ISteamRemoteStorage_FileExists", sf_12_13 },
    { "SteamAPI_ISteamRemoteStorage_FileForget", sf_12_5 },
    { "SteamAPI_ISteamRemoteStorage_FilePersisted", sf_12_14 },
    { "SteamAPI_ISteamRemoteStorage_FileRead", sf_12_1 },
    { "SteamAPI_ISteamRemoteStorage_FileReadAsync", sf_12_3 },
    { "SteamAPI_ISteamRemoteStorage_FileReadAsyncComplete", sf_12_4 },
    { "SteamAPI_ISteamRemoteStorage_FileShare", sf_12_7 },
    { "SteamAPI_ISteamRemoteStorage_FileWrite", sf_12_0 },
    { "SteamAPI_ISteamRemoteStorage_FileWriteAsync", sf_12_2 },
    { "SteamAPI_ISteamRemoteStorage_FileWriteStreamCancel", sf_12_12 },
    { "SteamAPI_ISteamRemoteStorage_FileWriteStreamClose", sf_12_11 },
    { "SteamAPI_ISteamRemoteStorage_FileWriteStreamOpen", sf_12_9 },
    { "SteamAPI_ISteamRemoteStorage_FileWriteStreamWriteChunk", sf_12_10 },
    { "SteamAPI_ISteamRemoteStorage_GetCachedUGCCount", sf_12_28 },
    { "SteamAPI_ISteamRemoteStorage_GetCachedUGCHandle", sf_12_29 },
    { "SteamAPI_ISteamRemoteStorage_GetFileCount", sf_12_18 },
    { "SteamAPI_ISteamRemoteStorage_GetFileNameAndSize", sf_12_19 },
    { "SteamAPI_ISteamRemoteStorage_GetFileSize", sf_12_15 },
    { "SteamAPI_ISteamRemoteStorage_GetFileTimestamp", sf_12_16 },
    { "SteamAPI_ISteamRemoteStorage_GetLocalFileChange", sf_12_56 },
    { "SteamAPI_ISteamRemoteStorage_GetLocalFileChangeCount", sf_12_55 },
    { "SteamAPI_ISteamRemoteStorage_GetPublishedFileDetails", sf_12_39 },
    { "SteamAPI_ISteamRemoteStorage_GetPublishedItemVoteDetails", sf_12_46 },
    { "SteamAPI_ISteamRemoteStorage_GetQuota", sf_12_20 },
    { "SteamAPI_ISteamRemoteStorage_GetSyncPlatforms", sf_12_17 },
    { "SteamAPI_ISteamRemoteStorage_GetUGCDetails", sf_12_26 },
    { "SteamAPI_ISteamRemoteStorage_GetUGCDownloadProgress", sf_12_25 },
    { "SteamAPI_ISteamRemoteStorage_GetUserPublishedItemVoteDetails", sf_12_48 },
    { "SteamAPI_ISteamRemoteStorage_IsCloudEnabledForAccount", sf_12_21 },
    { "SteamAPI_ISteamRemoteStorage_IsCloudEnabledForApp", sf_12_22 },
    { "SteamAPI_ISteamRemoteStorage_PublishVideo", sf_12_50 },
    { "SteamAPI_ISteamRemoteStorage_PublishWorkshopFile", sf_12_30 },
    { "SteamAPI_ISteamRemoteStorage_SetCloudEnabledForApp", sf_12_23 },
    { "SteamAPI_ISteamRemoteStorage_SetSyncPlatforms", sf_12_8 },
    { "SteamAPI_ISteamRemoteStorage_SetUserPublishedFileAction", sf_12_51 },
    { "SteamAPI_ISteamRemoteStorage_SubscribePublishedFile", sf_12_42 },
    { "SteamAPI_ISteamRemoteStorage_UGCDownload", sf_12_24 },
    { "SteamAPI_ISteamRemoteStorage_UGCDownloadToLocation", sf_12_54 },
    { "SteamAPI_ISteamRemoteStorage_UGCRead", sf_12_27 },
    { "SteamAPI_ISteamRemoteStorage_UnsubscribePublishedFile", sf_12_44 },
    { "SteamAPI_ISteamRemoteStorage_UpdatePublishedFileDescription", sf_12_35 },
    { "SteamAPI_ISteamRemoteStorage_UpdatePublishedFileFile", sf_12_32 },
    { "SteamAPI_ISteamRemoteStorage_UpdatePublishedFilePreviewFile", sf_12_33 },
    { "SteamAPI_ISteamRemoteStorage_UpdatePublishedFileSetChangeDescription", sf_12_45 },
    { "SteamAPI_ISteamRemoteStorage_UpdatePublishedFileTags", sf_12_37 },
    { "SteamAPI_ISteamRemoteStorage_UpdatePublishedFileTitle", sf_12_34 },
    { "SteamAPI_ISteamRemoteStorage_UpdatePublishedFileVisibility", sf_12_36 },
    { "SteamAPI_ISteamRemoteStorage_UpdateUserPublishedItemVote", sf_12_47 },
    { "SteamAPI_ISteamScreenshots_AddScreenshotToLibrary", sf_16_1 },
    { "SteamAPI_ISteamScreenshots_AddVRScreenshotToLibrary", sf_16_8 },
    { "SteamAPI_ISteamScreenshots_HookScreenshots", sf_16_3 },
    { "SteamAPI_ISteamScreenshots_IsScreenshotsHooked", sf_16_7 },
    { "SteamAPI_ISteamScreenshots_SetLocation", sf_16_4 },
    { "SteamAPI_ISteamScreenshots_TagPublishedFile", sf_16_6 },
    { "SteamAPI_ISteamScreenshots_TagUser", sf_16_5 },
    { "SteamAPI_ISteamScreenshots_TriggerScreenshot", sf_16_2 },
    { "SteamAPI_ISteamScreenshots_WriteScreenshot", sf_16_0 },
    { "SteamAPI_ISteamUGC_AddAppDependency", sf_22_83 },
    { "SteamAPI_ISteamUGC_AddContentDescriptor", sf_22_60 },
    { "SteamAPI_ISteamUGC_AddDependency", sf_22_81 },
    { "SteamAPI_ISteamUGC_AddExcludedTag", sf_22_22 },
    { "SteamAPI_ISteamUGC_AddItemKeyValueTag", sf_22_54 },
    { "SteamAPI_ISteamUGC_AddItemPreviewFile", sf_22_55 },
    { "SteamAPI_ISteamUGC_AddItemPreviewVideo", sf_22_56 },
    { "SteamAPI_ISteamUGC_AddItemToFavorites", sf_22_66 },
    { "SteamAPI_ISteamUGC_AddRequiredKeyValueTag", sf_22_39 },
    { "SteamAPI_ISteamUGC_AddRequiredTag", sf_22_20 },
    { "SteamAPI_ISteamUGC_AddRequiredTagGroup", sf_22_21 },
    { "SteamAPI_ISteamUGC_BInitWorkshopForGameServer", sf_22_76 },
    { "SteamAPI_ISteamUGC_CreateItem", sf_22_41 },
    { "SteamAPI_ISteamUGC_CreateQueryAllUGCRequestCursor", sf_22_2 },
    { "SteamAPI_ISteamUGC_CreateQueryAllUGCRequestPage", sf_22_1 },
    { "SteamAPI_ISteamUGC_CreateQueryUGCDetailsRequest", sf_22_3 },
    { "SteamAPI_ISteamUGC_CreateQueryUserUGCRequest", sf_22_0 },
    { "SteamAPI_ISteamUGC_DeleteItem", sf_22_86 },
    { "SteamAPI_ISteamUGC_DownloadItem", sf_22_75 },
    { "SteamAPI_ISteamUGC_GetAppDependencies", sf_22_85 },
    { "SteamAPI_ISteamUGC_GetItemDownloadInfo", sf_22_74 },
    { "SteamAPI_ISteamUGC_GetItemInstallInfo", sf_22_73 },
    { "SteamAPI_ISteamUGC_GetItemState", sf_22_72 },
    { "SteamAPI_ISteamUGC_GetItemUpdateProgress", sf_22_63 },
    { "SteamAPI_ISteamUGC_GetNumSubscribedItems", sf_22_70 },
    { "SteamAPI_ISteamUGC_GetQueryFirstUGCKeyValueTag", sf_22_17 },
    { "SteamAPI_ISteamUGC_GetQueryUGCAdditionalPreview", sf_22_14 },
    { "SteamAPI_ISteamUGC_GetQueryUGCChildren", sf_22_11 },
    { "SteamAPI_ISteamUGC_GetQueryUGCContentDescriptors", sf_22_18 },
    { "SteamAPI_ISteamUGC_GetQueryUGCKeyValueTag", sf_22_16 },
    { "SteamAPI_ISteamUGC_GetQueryUGCMetadata", sf_22_10 },
    { "SteamAPI_ISteamUGC_GetQueryUGCNumAdditionalPreviews", sf_22_13 },
    { "SteamAPI_ISteamUGC_GetQueryUGCNumKeyValueTags", sf_22_15 },
    { "SteamAPI_ISteamUGC_GetQueryUGCNumTags", sf_22_6 },
    { "SteamAPI_ISteamUGC_GetQueryUGCPreviewURL", sf_22_9 },
    { "SteamAPI_ISteamUGC_GetQueryUGCResult", sf_22_5 },
    { "SteamAPI_ISteamUGC_GetQueryUGCStatistic", sf_22_12 },
    { "SteamAPI_ISteamUGC_GetQueryUGCTag", sf_22_7 },
    { "SteamAPI_ISteamUGC_GetQueryUGCTagDisplayName", sf_22_8 },
    { "SteamAPI_ISteamUGC_GetSubscribedItems", sf_22_71 },
    { "SteamAPI_ISteamUGC_GetUserItemVote", sf_22_65 },
    { "SteamAPI_ISteamUGC_GetWorkshopEULAStatus", sf_22_88 },
    { "SteamAPI_ISteamUGC_ReleaseQueryUGCRequest", sf_22_19 },
    { "SteamAPI_ISteamUGC_RemoveAllItemKeyValueTags", sf_22_52 },
    { "SteamAPI_ISteamUGC_RemoveAppDependency", sf_22_84 },
    { "SteamAPI_ISteamUGC_RemoveContentDescriptor", sf_22_61 },
    { "SteamAPI_ISteamUGC_RemoveDependency", sf_22_82 },
    { "SteamAPI_ISteamUGC_RemoveItemFromFavorites", sf_22_67 },
    { "SteamAPI_ISteamUGC_RemoveItemKeyValueTags", sf_22_53 },
    { "SteamAPI_ISteamUGC_RemoveItemPreview", sf_22_59 },
    { "SteamAPI_ISteamUGC_RequestUGCDetails", sf_22_40 },
    { "SteamAPI_ISteamUGC_SendQueryUGCRequest", sf_22_4 },
    { "SteamAPI_ISteamUGC_SetAllowCachedResponse", sf_22_32 },
    { "SteamAPI_ISteamUGC_SetAllowLegacyUpload", sf_22_51 },
    { "SteamAPI_ISteamUGC_SetCloudFileNameFilter", sf_22_33 },
    { "SteamAPI_ISteamUGC_SetItemContent", sf_22_49 },
    { "SteamAPI_ISteamUGC_SetItemDescription", sf_22_44 },
    { "SteamAPI_ISteamUGC_SetItemMetadata", sf_22_46 },
    { "SteamAPI_ISteamUGC_SetItemPreview", sf_22_50 },
    { "SteamAPI_ISteamUGC_SetItemTags", sf_22_48 },
    { "SteamAPI_ISteamUGC_SetItemTitle", sf_22_43 },
    { "SteamAPI_ISteamUGC_SetItemUpdateLanguage", sf_22_45 },
    { "SteamAPI_ISteamUGC_SetItemVisibility", sf_22_47 },
    { "SteamAPI_ISteamUGC_SetLanguage", sf_22_31 },
    { "SteamAPI_ISteamUGC_SetMatchAnyTag", sf_22_34 },
    { "SteamAPI_ISteamUGC_SetRankedByTrendDays", sf_22_36 },
    { "SteamAPI_ISteamUGC_SetReturnAdditionalPreviews", sf_22_28 },
    { "SteamAPI_ISteamUGC_SetReturnChildren", sf_22_27 },
    { "SteamAPI_ISteamUGC_SetReturnKeyValueTags", sf_22_24 },
    { "SteamAPI_ISteamUGC_SetReturnLongDescription", sf_22_25 },
    { "SteamAPI_ISteamUGC_SetReturnMetadata", sf_22_26 },
    { "SteamAPI_ISteamUGC_SetReturnOnlyIDs", sf_22_23 },
    { "SteamAPI_ISteamUGC_SetReturnPlaytimeStats", sf_22_30 },
    { "SteamAPI_ISteamUGC_SetReturnTotalOnly", sf_22_29 },
    { "SteamAPI_ISteamUGC_SetSearchText", sf_22_35 },
    { "SteamAPI_ISteamUGC_SetTimeCreatedDateRange", sf_22_37 },
    { "SteamAPI_ISteamUGC_SetTimeUpdatedDateRange", sf_22_38 },
    { "SteamAPI_ISteamUGC_SetUserItemVote", sf_22_64 },
    { "SteamAPI_ISteamUGC_ShowWorkshopEULA", sf_22_87 },
    { "SteamAPI_ISteamUGC_StartItemUpdate", sf_22_42 },
    { "SteamAPI_ISteamUGC_StartPlaytimeTracking", sf_22_78 },
    { "SteamAPI_ISteamUGC_StopPlaytimeTracking", sf_22_79 },
    { "SteamAPI_ISteamUGC_StopPlaytimeTrackingForAllItems", sf_22_80 },
    { "SteamAPI_ISteamUGC_SubmitItemUpdate", sf_22_62 },
    { "SteamAPI_ISteamUGC_SubscribeItem", sf_22_68 },
    { "SteamAPI_ISteamUGC_SuspendDownloads", sf_22_77 },
    { "SteamAPI_ISteamUGC_UnsubscribeItem", sf_22_69 },
    { "SteamAPI_ISteamUGC_UpdateItemPreviewFile", sf_22_57 },
    { "SteamAPI_ISteamUGC_UpdateItemPreviewVideo", sf_22_58 },
    { "SteamAPI_ISteamUserStats_AttachLeaderboardUGC", sf_13_32 },
    { "SteamAPI_ISteamUserStats_ClearAchievement", sf_13_8 },
    { "SteamAPI_ISteamUserStats_DownloadLeaderboardEntries", sf_13_28 },
    { "SteamAPI_ISteamUserStats_DownloadLeaderboardEntriesForUsers", sf_13_29 },
    { "SteamAPI_ISteamUserStats_FindLeaderboard", sf_13_23 },
    { "SteamAPI_ISteamUserStats_FindOrCreateLeaderboard", sf_13_22 },
    { "SteamAPI_ISteamUserStats_GetAchievement", sf_13_6 },
    { "SteamAPI_ISteamUserStats_GetAchievementAchievedPercent", sf_13_37 },
    { "SteamAPI_ISteamUserStats_GetAchievementAndUnlockTime", sf_13_9 },
    { "SteamAPI_ISteamUserStats_GetAchievementDisplayAttribute", sf_13_12 },
    { "SteamAPI_ISteamUserStats_GetAchievementIcon", sf_13_11 },
    { "SteamAPI_ISteamUserStats_GetAchievementName", sf_13_15 },
    { "SteamAPI_ISteamUserStats_GetAchievementProgressLimitsFloat", sf_13_44 },
    { "SteamAPI_ISteamUserStats_GetAchievementProgressLimitsInt32", sf_13_43 },
    { "SteamAPI_ISteamUserStats_GetDownloadedLeaderboardEntry", sf_13_30 },
    { "SteamAPI_ISteamUserStats_GetGlobalStatDouble", sf_13_40 },
    { "SteamAPI_ISteamUserStats_GetGlobalStatHistoryDouble", sf_13_42 },
    { "SteamAPI_ISteamUserStats_GetGlobalStatHistoryInt64", sf_13_41 },
    { "SteamAPI_ISteamUserStats_GetGlobalStatInt64", sf_13_39 },
    { "SteamAPI_ISteamUserStats_GetLeaderboardDisplayType", sf_13_27 },
    { "SteamAPI_ISteamUserStats_GetLeaderboardEntryCount", sf_13_25 },
    { "SteamAPI_ISteamUserStats_GetLeaderboardName", sf_13_24 },
    { "SteamAPI_ISteamUserStats_GetLeaderboardSortMethod", sf_13_26 },
    { "SteamAPI_ISteamUserStats_GetMostAchievedAchievementInfo", sf_13_35 },
    { "SteamAPI_ISteamUserStats_GetNextMostAchievedAchievementInfo", sf_13_36 },
    { "SteamAPI_ISteamUserStats_GetNumAchievements", sf_13_14 },
    { "SteamAPI_ISteamUserStats_GetNumberOfCurrentPlayers", sf_13_33 },
    { "SteamAPI_ISteamUserStats_GetStatFloat", sf_13_2 },
    { "SteamAPI_ISteamUserStats_GetStatInt32", sf_13_1 },
    { "SteamAPI_ISteamUserStats_GetUserAchievement", sf_13_19 },
    { "SteamAPI_ISteamUserStats_GetUserAchievementAndUnlockTime", sf_13_20 },
    { "SteamAPI_ISteamUserStats_GetUserStatFloat", sf_13_18 },
    { "SteamAPI_ISteamUserStats_GetUserStatInt32", sf_13_17 },
    { "SteamAPI_ISteamUserStats_IndicateAchievementProgress", sf_13_13 },
    { "SteamAPI_ISteamUserStats_RequestCurrentStats", sf_13_0 },
    { "SteamAPI_ISteamUserStats_RequestGlobalAchievementPercentages", sf_13_34 },
    { "SteamAPI_ISteamUserStats_RequestGlobalStats", sf_13_38 },
    { "SteamAPI_ISteamUserStats_RequestUserStats", sf_13_16 },
    { "SteamAPI_ISteamUserStats_ResetAllStats", sf_13_21 },
    { "SteamAPI_ISteamUserStats_SetAchievement", sf_13_7 },
    { "SteamAPI_ISteamUserStats_SetStatFloat", sf_13_4 },
    { "SteamAPI_ISteamUserStats_SetStatInt32", sf_13_3 },
    { "SteamAPI_ISteamUserStats_StoreStats", sf_13_10 },
    { "SteamAPI_ISteamUserStats_UpdateAvgRateStat", sf_13_5 },
    { "SteamAPI_ISteamUserStats_UploadLeaderboardScore", sf_13_31 },
    { "SteamAPI_ISteamUser_AdvertiseGame", sf_1_20 },
    { "SteamAPI_ISteamUser_BIsBehindNAT", sf_1_19 },
    { "SteamAPI_ISteamUser_BIsPhoneIdentifying", sf_1_28 },
    { "SteamAPI_ISteamUser_BIsPhoneRequiringVerification", sf_1_29 },
    { "SteamAPI_ISteamUser_BIsPhoneVerified", sf_1_26 },
    { "SteamAPI_ISteamUser_BIsTwoFactorEnabled", sf_1_27 },
    { "SteamAPI_ISteamUser_BLoggedOn", sf_1_1 },
    { "SteamAPI_ISteamUser_BSetDurationControlOnlineState", sf_1_32 },
    { "SteamAPI_ISteamUser_BeginAuthSession", sf_1_15 },
    { "SteamAPI_ISteamUser_CancelAuthTicket", sf_1_17 },
    { "SteamAPI_ISteamUser_DecompressVoice", sf_1_11 },
    { "SteamAPI_ISteamUser_EndAuthSession", sf_1_16 },
    { "SteamAPI_ISteamUser_GetAuthSessionTicket", sf_1_13 },
    { "SteamAPI_ISteamUser_GetAuthTicketForWebApi", sf_1_14 },
    { "SteamAPI_ISteamUser_GetAvailableVoice", sf_1_9 },
    { "SteamAPI_ISteamUser_GetDurationControl", sf_1_31 },
    { "SteamAPI_ISteamUser_GetEncryptedAppTicket", sf_1_22 },
    { "SteamAPI_ISteamUser_GetGameBadgeLevel", sf_1_23 },
    { "SteamAPI_ISteamUser_GetHSteamUser", sf_1_0 },
    { "SteamAPI_ISteamUser_GetMarketEligibility", sf_1_30 },
    { "SteamAPI_ISteamUser_GetPlayerSteamLevel", sf_1_24 },
    { "SteamAPI_ISteamUser_GetSteamID", sf_1_2 },
    { "SteamAPI_ISteamUser_GetUserDataFolder", sf_1_6 },
    { "SteamAPI_ISteamUser_GetVoice", sf_1_10 },
    { "SteamAPI_ISteamUser_GetVoiceOptimalSampleRate", sf_1_12 },
    { "SteamAPI_ISteamUser_InitiateGameConnection_DEPRECATED", sf_1_3 },
    { "SteamAPI_ISteamUser_RequestEncryptedAppTicket", sf_1_21 },
    { "SteamAPI_ISteamUser_RequestStoreAuthURL", sf_1_25 },
    { "SteamAPI_ISteamUser_StartVoiceRecording", sf_1_7 },
    { "SteamAPI_ISteamUser_StopVoiceRecording", sf_1_8 },
    { "SteamAPI_ISteamUser_TerminateGameConnection_DEPRECATED", sf_1_4 },
    { "SteamAPI_ISteamUser_TrackAppUsageEvent", sf_1_5 },
    { "SteamAPI_ISteamUser_UserHasLicenseForApp", sf_1_18 },
    { "SteamAPI_ISteamUtils_BOverlayNeedsPresent", sf_3_18 },
    { "SteamAPI_ISteamUtils_CheckFileSignature", sf_3_19 },
    { "SteamAPI_ISteamUtils_DismissFloatingGamepadTextInput", sf_3_37 },
    { "SteamAPI_ISteamUtils_FilterText", sf_3_32 },
    { "SteamAPI_ISteamUtils_GetAPICallFailureReason", sf_3_12 },
    { "SteamAPI_ISteamUtils_GetAPICallResult", sf_3_13 },
    { "SteamAPI_ISteamUtils_GetAppID", sf_3_9 },
    { "SteamAPI_ISteamUtils_GetConnectedUniverse", sf_3_2 },
    { "SteamAPI_ISteamUtils_GetCurrentBatteryPower", sf_3_8 },
    { "SteamAPI_ISteamUtils_GetEnteredGamepadTextInput", sf_3_22 },
    { "SteamAPI_ISteamUtils_GetEnteredGamepadTextLength", sf_3_21 },
    { "SteamAPI_ISteamUtils_GetIPCCallCount", sf_3_15 },
    { "SteamAPI_ISteamUtils_GetIPCountry", sf_3_4 },
    { "SteamAPI_ISteamUtils_GetIPv6ConnectivityState", sf_3_33 },
    { "SteamAPI_ISteamUtils_GetImageRGBA", sf_3_6 },
    { "SteamAPI_ISteamUtils_GetImageSize", sf_3_5 },
    { "SteamAPI_ISteamUtils_GetSecondsSinceAppActive", sf_3_0 },
    { "SteamAPI_ISteamUtils_GetSecondsSinceComputerActive", sf_3_1 },
    { "SteamAPI_ISteamUtils_GetServerRealTime", sf_3_3 },
    { "SteamAPI_ISteamUtils_GetSteamUILanguage", sf_3_23 },
    { "SteamAPI_ISteamUtils_InitFilterText", sf_3_31 },
    { "SteamAPI_ISteamUtils_IsAPICallCompleted", sf_3_11 },
    { "SteamAPI_ISteamUtils_IsOverlayEnabled", sf_3_17 },
    { "SteamAPI_ISteamUtils_IsSteamChinaLauncher", sf_3_30 },
    { "SteamAPI_ISteamUtils_IsSteamInBigPictureMode", sf_3_26 },
    { "SteamAPI_ISteamUtils_IsSteamRunningInVR", sf_3_24 },
    { "SteamAPI_ISteamUtils_IsSteamRunningOnSteamDeck", sf_3_34 },
    { "SteamAPI_ISteamUtils_IsVRHeadsetStreamingEnabled", sf_3_28 },
    { "SteamAPI_ISteamUtils_SetGameLauncherMode", sf_3_36 },
    { "SteamAPI_ISteamUtils_SetOverlayNotificationInset", sf_3_25 },
    { "SteamAPI_ISteamUtils_SetOverlayNotificationPosition", sf_3_10 },
    { "SteamAPI_ISteamUtils_SetVRHeadsetStreamingEnabled", sf_3_29 },
    { "SteamAPI_ISteamUtils_SetWarningMessageHook", sf_3_16 },
    { "SteamAPI_ISteamUtils_ShowFloatingGamepadTextInput", sf_3_35 },
    { "SteamAPI_ISteamUtils_ShowGamepadTextInput", sf_3_20 },
    { "SteamAPI_ISteamUtils_StartVRDashboard", sf_3_27 },
    { "SteamAPI_ISteamVideo_GetOPFSettings", sf_26_2 },
    { "SteamAPI_ISteamVideo_GetOPFStringForApp", sf_26_3 },
    { "SteamAPI_ISteamVideo_GetVideoURL", sf_26_0 },
    { "SteamAPI_ISteamVideo_IsBroadcasting", sf_26_1 },
    { "SteamAPI_SteamUser_v023", NULL, 1, "user" },
    { "SteamAPI_SteamFriends_v017", NULL, 2, "user" },
    { "SteamAPI_SteamUtils_v010", NULL, 3, "user" },
    { "SteamAPI_SteamGameServerUtils_v010", NULL, 3, "gameserver" },
    { "SteamAPI_SteamMatchmaking_v009", NULL, 4, "user" },
    { "SteamAPI_SteamMatchmakingServers_v002", NULL, 9, "user" },
    { "SteamAPI_SteamGameSearch_v001", NULL, 10, "user" },
    { "SteamAPI_SteamParties_v002", NULL, 11, "user" },
    { "SteamAPI_SteamRemoteStorage_v016", NULL, 12, "user" },
    { "SteamAPI_SteamUserStats_v012", NULL, 13, "user" },
    { "SteamAPI_SteamApps_v008", NULL, 14, "user" },
    { "SteamAPI_SteamNetworking_v006", NULL, 15, "user" },
    { "SteamAPI_SteamGameServerNetworking_v006", NULL, 15, "gameserver" },
    { "SteamAPI_SteamScreenshots_v003", NULL, 16, "user" },
    { "SteamAPI_SteamMusic_v001", NULL, 17, "user" },
    { "SteamAPI_SteamMusicRemote_v001", NULL, 18, "user" },
    { "SteamAPI_SteamHTTP_v003", NULL, 19, "user" },
    { "SteamAPI_SteamGameServerHTTP_v003", NULL, 19, "gameserver" },
    { "SteamAPI_SteamInput_v006", NULL, 20, "user" },
    { "SteamAPI_SteamController_v008", NULL, 21, "user" },
    { "SteamAPI_SteamUGC_v017", NULL, 22, "user" },
    { "SteamAPI_SteamGameServerUGC_v017", NULL, 22, "gameserver" },
    { "SteamAPI_SteamAppList_v001", NULL, 23, "user" },
    { "SteamAPI_SteamHTMLSurface_v005", NULL, 24, "user" },
    { "SteamAPI_SteamInventory_v003", NULL, 25, "user" },
    { "SteamAPI_SteamGameServerInventory_v003", NULL, 25, "gameserver" },
    { "SteamAPI_SteamVideo_v002", NULL, 26, "user" },
    { "SteamAPI_SteamParentalSettings_v001", NULL, 27, "user" },
    { "SteamAPI_SteamRemotePlay_v001", NULL, 28, "user" },
    { "SteamAPI_SteamNetworkingMessages_SteamAPI_v002", NULL, 29, "user" },
    { "SteamAPI_SteamGameServerNetworkingMessages_SteamAPI_v002", NULL, 29, "gameserver" },
    { "SteamAPI_SteamNetworkingSockets_SteamAPI_v012", NULL, 30, "user" },
    { "SteamAPI_SteamGameServerNetworkingSockets_SteamAPI_v012", NULL, 30, "gameserver" },
    { "SteamAPI_SteamNetworkingUtils_SteamAPI_v004", NULL, 31, "global" },
    { "SteamAPI_SteamGameServer_v015", NULL, 32, "gameserver" },
    { "SteamAPI_SteamGameServerStats_v001", NULL, 33, "gameserver" },
};
const int y0s_nflats = sizeof y0s_flats / sizeof *y0s_flats;
