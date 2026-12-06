typedef struct {
    int destination;
    int word_04;
    int source;
    int word_0C;
    int word_10;
    int stride;
} Transfer;

typedef struct {
    unsigned int source;
    unsigned int destination;
    unsigned int control;
} DmaRegisters;

extern volatile DmaRegisters dma3;

void func_080094AC(const volatile Transfer *transfer, int source_offset, int destination_offset)
{
    int stride = transfer->stride;
    int source;
    int destination;

    source_offset *= stride;
    source = transfer->source + source_offset;
    destination_offset *= stride;
    destination = transfer->destination + destination_offset;

    dma3.source = source;
    dma3.destination = destination;
    dma3.control = (transfer->stride / 4) | 0x84000000;
    (void)dma3.control;
}
