#pragma once

#include "game/network_display.h"

class CNetworkServer : public CNetworkBase, public INetworkUDPEventProc {
public:
    CNetworkServer();
    virtual ~CNetworkServer();
    virtual void Reset();
    virtual void SubmitSetup(MatchSetup* setup);
    virtual bool ReadSetup(MatchSetup* setup);
    virtual void SendSetup();
    virtual void FinishSelection();
    virtual void ReceiveSetup(const CDPP_ACK_INFO*);
    virtual void PollInputs();
    virtual void ReceiveInputs(CDPP_INPUT*);
    virtual bool AdvanceFrame();
    virtual bool EnterScene(int scene);
    virtual void SetScene(int scene);
    virtual int PeerScene();
    virtual void SetDelay(int frames);
    virtual signed char FrameValue();
    virtual bool Disconnected();
    virtual bool SetupReady();

    virtual void PeerMessage(unsigned int peer, const unsigned char* data, unsigned int size);
    virtual int Admission(unsigned int peer, int* flags, const SessionRequest* request,
                          unsigned int size, const SessionIdentity** identity, unsigned short* length);

    int delay_samples;
    int delay_total;
    unsigned int acknowledged_frame;
};

class CNetworkClient : public CNetworkBase, public INetworkUDPEventProc {
public:
    CNetworkClient();
    virtual ~CNetworkClient();
    virtual void SubmitSetup(MatchSetup* setup);
    virtual bool ReadSetup(MatchSetup* setup);
    virtual void SendSetup();
    virtual void FinishSelection();
    virtual void ReceiveSetup(const CDPP_ACK_INFO*);
    virtual void PollInputs();
    virtual void ReceiveInputs(CDPP_INPUT*);
    virtual bool AdvanceFrame();
    virtual bool EnterScene(int scene);
    virtual void SetScene(int scene);
    virtual int PeerScene();
    virtual void SetDelay(int frames);
    virtual signed char FrameValue();
    virtual bool Disconnected();
    virtual bool SetupReady();

    virtual void Accepted(int flags, const SessionIdentity* data, unsigned int size);
    virtual void Rejected(int reason);
    virtual void Receive(const unsigned char* data, unsigned int size);
    virtual void PeerMessage(unsigned int peer, const unsigned char* data, unsigned int size);
    virtual int Admission(unsigned int peer, int* flags, const SessionRequest* request,
                          unsigned int size, const SessionIdentity** identity, unsigned short* length);

    int spectator;
    bool unknown_6ec;
};

TH123_SIZE(CNetworkServer, 0x6f4);
TH123_SIZE(CNetworkClient, 0x6f0);
TH123_OFFSET(CNetworkServer, delay_samples, 0x6e8);
TH123_OFFSET(CNetworkClient, unknown_6ec, 0x6ec);
