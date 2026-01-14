#ifndef _WB_MEM
#define _WB_MEM

#include <systemc.h>

SC_MODULE(wb_mem) {
    sc_in<bool> clk;
    // WB Slave
    sc_in <uint>  wbs_addr_i;
    sc_in <float> wbs_data_i;
    sc_out<float> wbs_data_o;
    sc_in <bool>  wbs_we_i;
    sc_in <bool>  wbs_stb_i;
    sc_out<bool>  wbs_ack_o;

    SC_HAS_PROCESS(wb_mem);
    void handle_bus();
    void form_resp();
    void print() const;

    wb_mem(sc_module_name name);
    ~wb_mem();

    float config_mem[256] = {0.0};
};

#endif