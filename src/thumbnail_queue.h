// Only the UI thread owns textures, age and the outstanding request count.
// A worker exclusively owns one image until it publishes imagePending.
enum { MAX_THUMB_REQUESTS = 32 };
static pthread_mutex_t queueMutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t queueWake = PTHREAD_COND_INITIALIZER;
static int requests[MAX_THUMB_REQUESTS], queueHead, queued, outstanding;
static bool stopping, requested[MAX_POSSIBLE_WALLPAPERS];
static unsigned thumbFrame, lastVisible[MAX_POSSIBLE_WALLPAPERS];

static bool ThumbnailReady(int i) {
    if (i < 0 || i >= wallpaper_count) return false;
    lastVisible[i] = thumbFrame;
    if (atomic_load(&wallpapers[i].loaded)) return true;
    if (requested[i] || outstanding == MAX_THUMB_REQUESTS) return false;
    requested[i] = true;
    outstanding++;
    pthread_mutex_lock(&queueMutex);
    requests[(queueHead + queued++) % MAX_THUMB_REQUESTS] = i;
    pthread_cond_signal(&queueWake);
    pthread_mutex_unlock(&queueMutex);
    return false;
}

static void *LoaderThread(void *unused) {
    for (;;) {
        pthread_mutex_lock(&queueMutex);
        while (!queued && !stopping) pthread_cond_wait(&queueWake, &queueMutex);
        if (stopping) {
            pthread_mutex_unlock(&queueMutex);
            return NULL;
        }
        int i = requests[queueHead];
        queueHead = (queueHead + 1) % MAX_THUMB_REQUESTS;
        queued--;
        pthread_mutex_unlock(&queueMutex);
        pendingImages[i] = LoadThumbnailImage(wallpapers[i].path);
        atomic_store(&imagePending[i], true);
    }
}

static void StopLoaders(pthread_t *loaders, int count) {
    pthread_mutex_lock(&queueMutex);
    stopping = true;
    pthread_cond_broadcast(&queueWake);
    pthread_mutex_unlock(&queueMutex);
    for (int i = 0; i < count; ++i) pthread_join(loaders[i], NULL);
    stopping = false;
    queueHead = queued = outstanding = 0;
    memset(requested, 0, sizeof(requested));
}

static void UploadImages(void) {
    thumbFrame++;
    int uploads = 0;
    for (int i = 0; i < wallpaper_count; ++i) {
        // Keep recently visible rows for reverse scrolling. Do not retain
        // earlier pages, even in a persistent carousel.
        unsigned age = thumbFrame - lastVisible[i];
        if (atomic_load(&wallpapers[i].loaded) && age > 2 && (age > 45 || outstanding)) {
            UnloadTexture(wallpapers[i].texture);
            wallpapers[i].texture = (Texture2D){0};
            atomic_store(&wallpapers[i].loaded, false);
        }
        if (uploads >= 6 || !atomic_load(&imagePending[i])) continue;
        Image img = pendingImages[i];
        if (img.data && age <= 2) {
            wallpapers[i].texture = LoadTextureFromImage(img);
            SetTextureFilter(wallpapers[i].texture, TEXTURE_FILTER_BILINEAR);
            atomic_store(&wallpapers[i].loaded, true);
            uploads++;
        }
        if (img.data) UnloadImage(img);
        atomic_store(&imagePending[i], false);
        requested[i] = false;
        outstanding--;
    }
}
