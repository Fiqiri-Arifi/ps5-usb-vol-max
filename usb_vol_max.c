/*
 * ps5-usb-vol-max - Set PS5 FreeBSD USB audio mixer playback channels to 100%
 *
 * Copyright (C) 2026 Fiqiri Arifi
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>

#define MIXER_READ(dev)          (0x40044d00u | ((unsigned)(dev)))
#define MIXER_WRITE(dev)         (0xc0044d00u | ((unsigned)(dev)))
#define SOUND_MIXER_VOLUME       0
#define SOUND_MIXER_PCM          4
#define SOUND_MIXER_READ_DEVMASK 0x40044dfeu

typedef struct notify_request {
    char reserved[45];
    char message[3075];
} notify_request_t;

int sceKernelSendNotificationRequest(int, notify_request_t *, size_t, int);

static void send_toast(const char *msg) {
    notify_request_t req;
    memset(&req, 0, sizeof(req));
    snprintf(req.message, sizeof(req.message), "%s", msg);
    sceKernelSendNotificationRequest(0, &req, sizeof(req), 0);
}

int main(void) {
    int found = 0;
    int changed = 0;
    int first_before_vol = -1;
    int first_before_pcm = -1;
    int first_after_vol = -1;
    int first_after_pcm = -1;

    for (int unit = 0; unit < 8; unit++) {
        char path[32];
        snprintf(path, sizeof(path), "/dev/mixer%d", unit);
        int fd = open(path, O_RDWR);
        if (fd < 0) {
            continue;
        }
        found++;

        int devmask = 0;
        if (ioctl(fd, SOUND_MIXER_READ_DEVMASK, &devmask) != 0) {
            devmask = (1 << SOUND_MIXER_VOLUME) | (1 << SOUND_MIXER_PCM);
        }

        int v_before = -1, p_before = -1;
        int v_after = -1, p_after = -1;

        if (devmask & (1 << SOUND_MIXER_VOLUME)) {
            ioctl(fd, MIXER_READ(SOUND_MIXER_VOLUME), &v_before);
            int target = (100 << 8) | 100;
            if (ioctl(fd, MIXER_WRITE(SOUND_MIXER_VOLUME), &target) == 0) {
                ioctl(fd, MIXER_READ(SOUND_MIXER_VOLUME), &v_after);
                if (v_before != v_after) changed++;
            }
        }
        if (devmask & (1 << SOUND_MIXER_PCM)) {
            ioctl(fd, MIXER_READ(SOUND_MIXER_PCM), &p_before);
            int target = (100 << 8) | 100;
            if (ioctl(fd, MIXER_WRITE(SOUND_MIXER_PCM), &target) == 0) {
                ioctl(fd, MIXER_READ(SOUND_MIXER_PCM), &p_after);
                if (p_before != p_after) changed++;
            }
        }

        printf("[usb_vol_max] %s: vol %d->%d, pcm %d->%d\n",
               path,
               v_before >= 0 ? (v_before & 0xff) : -1,
               v_after >= 0 ? (v_after & 0xff) : -1,
               p_before >= 0 ? (p_before & 0xff) : -1,
               p_after >= 0 ? (p_after & 0xff) : -1);

        if (first_after_vol < 0 && v_after >= 0) {
            first_before_vol = v_before & 0xff;
            first_after_vol = v_after & 0xff;
        }
        if (first_after_pcm < 0 && p_after >= 0) {
            first_before_pcm = p_before & 0xff;
            first_after_pcm = p_after & 0xff;
        }

        close(fd);
    }

    char toast[256];
    if (found == 0) {
        snprintf(toast, sizeof(toast), "USB Volume Max: No USB audio mixer found");
    } else if (changed > 0) {
        int prev = first_before_vol >= 0 ? first_before_vol : first_before_pcm;
        int now  = first_after_vol  >= 0 ? first_after_vol  : first_after_pcm;
        snprintf(toast, sizeof(toast), "USB Headset Volume: %d%% (was %d%%)", now, prev);
    } else {
        int now = first_after_vol >= 0 ? first_after_vol : first_after_pcm;
        snprintf(toast, sizeof(toast), "USB Headset Volume: Already %d%%", now);
    }

    printf("[usb_vol_max] %s\n", toast);
    fflush(stdout);
    send_toast(toast);
    return 0;
}
