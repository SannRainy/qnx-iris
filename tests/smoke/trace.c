#include <stdio.h>
#include <sys/trace.h>
#include <sys/traceparser.h>

static int count_buffer(struct traceparser_state *state, void *data, unsigned header,
                        unsigned time, unsigned *words, unsigned count) {
    (void)state;
    (void)header;
    (void)time;
    (void)words;
    (void)count;
    ++*(unsigned long long *)data;
    return 0;
}

int main(int argc, char **argv) {
    if (argc != 2) {
        fprintf(stderr, "usage: iris-trace-smoke capture.kev\n");
        return 2;
    }
    struct traceparser_state *parser = traceparser_init(NULL);
    if (!parser) {
        perror("traceparser_init");
        return 1;
    }
    unsigned long long buffers = 0;
    int ok = traceparser_cs(parser, &buffers, count_buffer, _NTO_TRACE_CONTROL,
                            _NTO_TRACE_CONTROLBUFFER) == 0 &&
             traceparser(parser, NULL, argv[1]) == 0;
    if (!ok) {
        perror("traceparser");
    }
    traceparser_destroy(&parser);
    printf("CONTROLBUFFER events: %llu\n", buffers);
    return ok && buffers > 0 ? 0 : 1;
}
