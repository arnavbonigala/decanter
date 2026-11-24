#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <windows.h>
#include "steam/steam_api.h"
#include "steam/steam_api_flat.h"

static FILE* lg;
static void L(const char* fmt, ...) {
    char b[512];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(b, sizeof b, fmt, ap);
    va_end(ap);
    fprintf(lg, "%s\n", b);
    fflush(lg);
    printf("%s\n", b);
}

static unsigned tag(uint64 v) { return (unsigned)(v % 99991); }

static int pending;

static void __cdecl WarnHook(int severity, const char* text) { L("warning hook severity=%d", severity); }

struct ServerList : ISteamMatchmakingServerListResponse {
    int responded = 0, failed = 0, done = 0;
    void ServerResponded(HServerListRequest req, int i) override {
        gameserveritem_t* g = SteamMatchmakingServers()->GetServerDetails(req, i);
        if (!responded++) L("ServerResponded details_nonnull=%d app=%u", g != NULL, g ? g->m_nAppID : 0);
    }
    void ServerFailedToRespond(HServerListRequest, int) override { failed++; }
    void RefreshComplete(HServerListRequest req, EMatchMakingServerResponse r) override {
        L("RefreshComplete response_ok=%d count_ok=%d", r >= 0 && r <= 2, SteamMatchmakingServers()->GetServerCount(req) >= 0);
        done = 1;
        pending--;
    }
};
static CSteamID me;
static uint64 created;

struct Test {
    STEAM_CALLBACK(Test, OnStats, UserStatsReceived_t);
    STEAM_CALLBACK(Test, OnEnter, LobbyEnter_t);
    STEAM_CALLBACK(Test, OnWebTicket, GetTicketForWebApiResponse_t);
    STEAM_CALLBACK(Test, OnSessionTicket, GetAuthSessionTicketResponse_t);
    CCallResult<Test, LobbyCreated_t> crCreate;
    CCallResult<Test, LobbyMatchList_t> crList;
    CCallResult<Test, UserStatsReceived_t> crUserStats;
    CCallResult<Test, LeaderboardFindResult_t> crFind;
    CCallResult<Test, LeaderboardScoresDownloaded_t> crScores;
    int statsCallbacks = 0;

    void Created(LobbyCreated_t* p, bool io) {
        created = p->m_ulSteamIDLobby;
        L("LobbyCreated_t io=%d result=%d lobby_nonzero=%d lobby_is_lobby=%d size=%d", io, p->m_eResult, p->m_ulSteamIDLobby != 0,
          CSteamID(p->m_ulSteamIDLobby).IsLobby(), (int)sizeof *p);
        CSteamID lobby(p->m_ulSteamIDLobby);
        SteamMatchmaking()->SetLobbyData(lobby, "y0key", "y0value");
        L("GetLobbyData=%s members=%d owner_is_me=%d", SteamMatchmaking()->GetLobbyData(lobby, "y0key"),
          SteamMatchmaking()->GetNumLobbyMembers(lobby), SteamMatchmaking()->GetLobbyOwner(lobby) == me);
        pending--;
    }
    void Listed(LobbyMatchList_t* p, bool io) {
        L("LobbyMatchList_t io=%d count_ok=%d size=%d", io, p->m_nLobbiesMatching < 1000, (int)sizeof *p);
        pending--;
    }
    void UserStats(UserStatsReceived_t* p, bool io) {
        L("UserStatsReceived_t(call) io=%d game=%llu result=%d user_is_me=%d size=%d", io, p->m_nGameID, p->m_eResult, p->m_steamIDUser == me, (int)sizeof *p);
        int32 games = -1;
        float feet = -1;
        bool a = SteamUserStats()->GetStat("NumGames", &games);
        bool b = SteamUserStats()->GetStat("FeetTraveled", &feet);
        L("GetStat int ok=%d value=%d float ok=%d value=%d", a, games, b, (int)(feet * 100));
        pending--;
    }
    void Found(LeaderboardFindResult_t* p, bool io) {
        L("LeaderboardFindResult_t io=%d found=%d name=%s", io, p->m_bLeaderboardFound,
          p->m_bLeaderboardFound ? SteamUserStats()->GetLeaderboardName(p->m_hSteamLeaderboard) : "-");
        if (p->m_bLeaderboardFound) {
            crScores.Set(SteamUserStats()->DownloadLeaderboardEntries(p->m_hSteamLeaderboard, k_ELeaderboardDataRequestGlobal, 1, 3), this, &Test::Scores);
            return;
        }
        pending--;
    }
    void Scores(LeaderboardScoresDownloaded_t* p, bool io) {
        L("LeaderboardScoresDownloaded_t io=%d count=%d", io, p->m_cEntryCount);
        for (int i = 0; i < p->m_cEntryCount && i < 3; i++) {
            LeaderboardEntry_t e;
            memset(&e, 0xcc, sizeof e);
            bool ok = SteamUserStats()->GetDownloadedLeaderboardEntry(p->m_hSteamLeaderboardEntries, i, &e, NULL, 0);
            L("entry %d ok=%d rank=%d score=%d details=%d ugc=%llx user=%u", i, ok, e.m_nGlobalRank, e.m_nScore, e.m_cDetails,
              (unsigned long long)e.m_hUGC, tag(e.m_steamIDUser.ConvertToUint64()));
        }
        pending--;
    }
};

void Test::OnStats(UserStatsReceived_t* p) {
    if (statsCallbacks++) return;
    L("UserStatsReceived_t(callback) game=%llu result=%d user_is_me=%d", p->m_nGameID, p->m_eResult, p->m_steamIDUser == me);
}
void Test::OnEnter(LobbyEnter_t* p) {
    L("LobbyEnter_t lobby_matches=%d perms=%u locked=%d response=%u", created && p->m_ulSteamIDLobby == created, p->m_rgfChatPermissions,
      p->m_bLocked, p->m_EChatRoomEnterResponse);
}
void Test::OnWebTicket(GetTicketForWebApiResponse_t* p) {
    L("GetTicketForWebApiResponse_t result=%d ticket_bytes_ok=%d handle_nonzero=%d", p->m_eResult, p->m_cubTicket > 0, p->m_hAuthTicket != 0);
    pending--;
}
void Test::OnSessionTicket(GetAuthSessionTicketResponse_t* p) {
    L("GetAuthSessionTicketResponse_t result=%d handle_nonzero=%d", p->m_eResult, p->m_hAuthTicket != 0);
}

static void common(void) {
    me = SteamUser()->GetSteamID();
    L("logged_on=%d id_valid=%d individual=%d user=%u flat_same=%d", SteamUser()->BLoggedOn(), me.IsValid(), me.BIndividualAccount(), tag(me.ConvertToUint64()),
      SteamAPI_ISteamUser_GetSteamID(SteamUser()) == me.ConvertToUint64());
    SteamClient()->SetWarningMessageHook(&WarnHook);
    L("appid=%u persona_len_ok=%d universe=%d", SteamUtils()->GetAppID(), strlen(SteamFriends()->GetPersonaName()) > 0, SteamUtils()->GetConnectedUniverse());
    uint8 ticket[1024];
    uint32 n = 0;
    SteamNetworkingIdentity id;
    id.Clear();
    HAuthTicket h = SteamUser()->GetAuthSessionTicket(ticket, sizeof ticket, &n, &id);
    L("GetAuthSessionTicket handle_nonzero=%d bytes_ok=%d", h != 0, n > 0 && n <= sizeof ticket);
    P2PSessionState_t st;
    L("GetP2PSessionState(me)=%d", SteamNetworking()->GetP2PSessionState(me, &st));
    L("stats sizes LobbyCreated_t=%d UserStatsReceived_t=%d LeaderboardEntry_t=%d", (int)sizeof(LobbyCreated_t), (int)sizeof(UserStatsReceived_t), (int)sizeof(LeaderboardEntry_t));
}

static int run_callbacks(void) {
    Test t;
    common();
    SteamUserStats()->RequestCurrentStats();
    t.crUserStats.Set(SteamUserStats()->RequestUserStats(me), &t, &Test::UserStats);
    t.crList.Set(SteamMatchmaking()->RequestLobbyList(), &t, &Test::Listed);
    t.crCreate.Set(SteamMatchmaking()->CreateLobby(k_ELobbyTypePrivate, 4), &t, &Test::Created);
    t.crFind.Set(SteamUserStats()->FindLeaderboard("Feet Traveled"), &t, &Test::Found);
    SteamUser()->GetAuthTicketForWebApi("y0test");
    pending = 6;
    ServerList sl;
    HServerListRequest req = SteamMatchmakingServers()->RequestLANServerList(480, &sl);
    for (int i = 0; i < 400 && pending > 0; i++) { SteamAPI_RunCallbacks(); Sleep(50); }
    L("pending=%d stats_callbacks_ok=%d lan_done=%d", pending, t.statsCallbacks > 0, sl.done);
    SteamMatchmakingServers()->ReleaseRequest(req);
    if (created) SteamMatchmaking()->LeaveLobby(CSteamID(created));
    return pending;
}

static int run_manual(void) {
    common();
    HSteamPipe pipe = SteamAPI_GetHSteamPipe();
    L("pipe_nonzero=%d", pipe != 0);
    SteamAPICall_t want[2] = { SteamMatchmaking()->CreateLobby(k_ELobbyTypePrivate, 4), SteamUserStats()->RequestUserStats(me) };
    int left = 2, total = 0;
    for (int i = 0; i < 400 && left > 0; i++) {
        SteamAPI_ManualDispatch_RunFrame(pipe);
        CallbackMsg_t m;
        while (SteamAPI_ManualDispatch_GetNextCallback(pipe, &m)) {
            total++;
            if (m.m_iCallback == SteamAPICallCompleted_t::k_iCallback) {
                SteamAPICallCompleted_t* cc = (SteamAPICallCompleted_t*)m.m_pubParam;
                if (cc->m_hAsyncCall == want[0] || cc->m_hAsyncCall == want[1]) {
                    L("SteamAPICallCompleted_t callback=%d param=%u msg_size=%d", cc->m_iCallback, cc->m_cubParam, m.m_cubParam);
                    char buf[256];
                    bool failed = true;
                    bool ok = SteamAPI_ManualDispatch_GetAPICallResult(pipe, cc->m_hAsyncCall, buf, cc->m_cubParam, cc->m_iCallback, &failed);
                    if (cc->m_iCallback == LobbyCreated_t::k_iCallback) {
                        LobbyCreated_t* r = (LobbyCreated_t*)buf;
                        created = r->m_ulSteamIDLobby;
                        L("manual LobbyCreated_t ok=%d failed=%d result=%d lobby_is_lobby=%d", ok, failed, r->m_eResult, CSteamID(r->m_ulSteamIDLobby).IsLobby());
                    } else {
                        UserStatsReceived_t* r = (UserStatsReceived_t*)buf;
                        L("manual UserStatsReceived_t ok=%d failed=%d game=%llu result=%d user_is_me=%d", ok, failed, r->m_nGameID, r->m_eResult, r->m_steamIDUser == me);
                        bool viaUtils = SteamUtils()->GetAPICallResult(cc->m_hAsyncCall, buf, sizeof buf, cc->m_iCallback, &failed);
                        L("utils GetAPICallResult after manual ok=%d", viaUtils);
                    }
                    left--;
                }
            } else if (m.m_iCallback == LobbyEnter_t::k_iCallback) {
                LobbyEnter_t* e = (LobbyEnter_t*)m.m_pubParam;
                L("manual LobbyEnter_t size=%d response=%u lobby_matches=%d", m.m_cubParam, e->m_EChatRoomEnterResponse, created && e->m_ulSteamIDLobby == created);
            } else if (m.m_iCallback == UserStatsReceived_t::k_iCallback) {
                L("manual UserStatsReceived_t callback size=%d", m.m_cubParam);
            }
            SteamAPI_ManualDispatch_FreeLastCallback(pipe);
        }
        Sleep(50);
    }
    L("left=%d callbacks_seen=%d", left, total > 0);
    if (created) SteamMatchmaking()->LeaveLobby(CSteamID(created));
    return left;
}

int main(int argc, char** argv) {
    int manual = argc > 1 && !strcmp(argv[1], "manual");
    lg = fopen(manual ? "q32m.log" : "q32.log", "w");
    bool ok = SteamAPI_Init();
    if (ok && manual) SteamAPI_ManualDispatch_Init();
    L("SteamAPI_Init=%d manual=%d", ok, manual);
    if (!ok) return 1;
    int r = manual ? run_manual() : run_callbacks();
    SteamAPI_Shutdown();
    L("done %d", r);
    fclose(lg);
    return r;
}
