#ifdef __APPLE__

#import <Foundation/Foundation.h>
#import <MediaPlayer/MediaPlayer.h>

#include "platform/MediaSessionBridge.h"

#include <QMetaObject>

namespace memi::platform {

struct MacSessionHandle {
    MediaSessionBridge* bridge = nullptr;
    id playTarget = nil;
    id pauseTarget = nil;
    id toggleTarget = nil;
    id nextTarget = nil;
    id prevTarget = nil;
};

void* createMacMediaSession(MediaSessionBridge* bridge) {
    auto* handle = new MacSessionHandle();
    handle->bridge = bridge;

    MPRemoteCommandCenter* center = [MPRemoteCommandCenter sharedCommandCenter];
    handle->playTarget = [center.playCommand addTargetWithHandler:^MPRemoteCommandHandlerStatus(MPRemoteCommandEvent*) {
        QMetaObject::invokeMethod(bridge, [bridge]() { emit bridge->playRequested(); }, Qt::QueuedConnection);
        return MPRemoteCommandHandlerStatusSuccess;
    }];
    handle->pauseTarget = [center.pauseCommand addTargetWithHandler:^MPRemoteCommandHandlerStatus(MPRemoteCommandEvent*) {
        QMetaObject::invokeMethod(bridge, [bridge]() { emit bridge->pauseRequested(); }, Qt::QueuedConnection);
        return MPRemoteCommandHandlerStatusSuccess;
    }];
    handle->toggleTarget = [center.togglePlayPauseCommand addTargetWithHandler:^MPRemoteCommandHandlerStatus(MPRemoteCommandEvent*) {
        QMetaObject::invokeMethod(bridge, [bridge]() { emit bridge->playPauseRequested(); }, Qt::QueuedConnection);
        return MPRemoteCommandHandlerStatusSuccess;
    }];
    handle->nextTarget = [center.nextTrackCommand addTargetWithHandler:^MPRemoteCommandHandlerStatus(MPRemoteCommandEvent*) {
        QMetaObject::invokeMethod(bridge, [bridge]() { emit bridge->nextRequested(); }, Qt::QueuedConnection);
        return MPRemoteCommandHandlerStatusSuccess;
    }];
    handle->prevTarget = [center.previousTrackCommand addTargetWithHandler:^MPRemoteCommandHandlerStatus(MPRemoteCommandEvent*) {
        QMetaObject::invokeMethod(bridge, [bridge]() { emit bridge->previousRequested(); }, Qt::QueuedConnection);
        return MPRemoteCommandHandlerStatusSuccess;
    }];
    return handle;
}

void updateMacMediaSession(void* rawHandle, const MediaSessionState& state) {
    if (!rawHandle) {
        return;
    }
    NSMutableDictionary* info = [NSMutableDictionary dictionary];
    if (!state.title.isEmpty()) {
        info[MPMediaItemPropertyTitle] = state.title.toNSString();
    }
    if (!state.artist.isEmpty()) {
        info[MPMediaItemPropertyArtist] = state.artist.toNSString();
    }
    if (!state.album.isEmpty()) {
        info[MPMediaItemPropertyAlbumTitle] = state.album.toNSString();
    }
    if (state.durationSeconds > 0.0) {
        info[MPMediaItemPropertyPlaybackDuration] = @(state.durationSeconds);
    }
    info[MPNowPlayingInfoPropertyElapsedPlaybackTime] = @(state.positionSeconds);
    info[MPNowPlayingInfoPropertyPlaybackRate] =
        @(state.playbackState == engine::PlaybackState::Playing ? state.rate : 0.0);

    MPNowPlayingInfoCenter* center = [MPNowPlayingInfoCenter defaultCenter];
    center.nowPlayingInfo = info;
    if (state.playbackState == engine::PlaybackState::Playing) {
        center.playbackState = MPNowPlayingPlaybackStatePlaying;
    } else if (state.playbackState == engine::PlaybackState::Paused) {
        center.playbackState = MPNowPlayingPlaybackStatePaused;
    } else {
        center.playbackState = MPNowPlayingPlaybackStateStopped;
    }
}

void destroyMacMediaSession(void* rawHandle) {
    auto* handle = static_cast<MacSessionHandle*>(rawHandle);
    if (!handle) {
        return;
    }
    MPRemoteCommandCenter* center = [MPRemoteCommandCenter sharedCommandCenter];
    [center.playCommand removeTarget:handle->playTarget];
    [center.pauseCommand removeTarget:handle->pauseTarget];
    [center.togglePlayPauseCommand removeTarget:handle->toggleTarget];
    [center.nextTrackCommand removeTarget:handle->nextTarget];
    [center.previousTrackCommand removeTarget:handle->prevTarget];
    [MPNowPlayingInfoCenter defaultCenter].nowPlayingInfo = nil;
    delete handle;
}

} // namespace memi::platform

#endif // __APPLE__
