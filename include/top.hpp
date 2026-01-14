#ifndef _TOP
#define _TOP

#include <sysc/kernel/sc_module.h>
#include <systemc.h>
#include "IOctrl.hpp"
#include "wb_interconnect.hpp"
#include "wb_mem.hpp"

SC_MODULE(top) {
    sc_in<bool> clk;

    IOctrl IOctrl_inst;
    wb_interconnect intercon_inst;
    wb_mem conf_mem_inst;

    SC_HAS_PROCESS(top);

    top(sc_module_name name);
    ~top();

    void start();

    // wishbone connections
    sc_signal<uint>  wbm_io_addr;
    sc_signal<float> wbm_io_data_w;
    sc_signal<float> wbm_io_data_r;
    sc_signal<bool>  wbm_io_we;
    sc_signal<bool>  wbm_io_stb;
    sc_signal<bool>  wbm_io_ack;

    sc_signal<uint>  wbs_mem_addr;
    sc_signal<float> wbs_mem_data_w;
    sc_signal<float> wbs_mem_data_r;
    sc_signal<bool>  wbs_mem_we;
    sc_signal<bool>  wbs_mem_stb;
    sc_signal<bool>  wbs_mem_ack;

};

#endif