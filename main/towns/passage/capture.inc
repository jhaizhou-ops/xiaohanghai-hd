// QA only. Read the whole presentation stream, including events outside
// Lisbon and the controller-driven menu transitions, in presented order.
static int tour_active;
static FILE *tour_clock;
static unsigned long long tour_index;
const char *tour = getenv("DM_LS_JOURNEY");
if (tour && (tour[0] == '1' || tour[0] == '2')) {
    if (!tour_active) {
        tour_clock = fopen("journey.tsv", "w");
        tour_active = 1;
        MLOG("[take] full presentation capture start");
    }
    if (tour_clock) {
        extern _Atomic unsigned long long dm_ls_pcm;
        fprintf(tour_clock, "%llu\t%llu\t%llu\t%llu\n", tour_index++, (unsigned long long)frame,
                (unsigned long long)now_ns(), atomic_load(&dm_ls_pcm));
        if (tour_index % 30 == 0) fflush(tour_clock);
    }
    if (tour[0] == '1') {
        static const int all[4]; id<MTLTexture> one = takeFrame(src, ev_val, ticket);
        if (one) present_shot(one, "@company", all, ev_val, &shot_ready);
    }
} else if (tour_active) {
    if (tour_clock) fclose(tour_clock);
    tour_clock = NULL;
    tour_active = 0;
    takeEnd();
    MLOG("[take] full presentation capture end %llu", tour_index);
}
