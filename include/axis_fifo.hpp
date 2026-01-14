#ifndef _AXIS_FIFO
#define _AXIS_FIFO

#include <systemc.h>
#include <queue>

SC_MODULE(axis_fifo) {
    sc_in<bool> clk;

    // AXI-Stream sink from IO
    sc_in <float> fifo_s_axis_tdata_i;
    sc_in <bool>  fifo_s_axis_tvalid_i;
    sc_out<bool>  fifo_s_axis_tready_i;
    sc_in <bool>  fifo_s_axis_tlast_i;

    // AXI-Stream source to PEs
    sc_out<float> fifo_m_axis_tdata_o;
    sc_out<bool>  fifo_m_axis_tvalid_o;
    sc_in <bool>  fifo_m_axis_tready_o;
    sc_out<bool>  fifo_m_axis_tlast_o;

    SC_HAS_PROCESS(axis_fifo);
    void process_stream();

    axis_fifo(sc_module_name name);
    ~axis_fifo();

    std::queue<float> fifo;
};

#endif