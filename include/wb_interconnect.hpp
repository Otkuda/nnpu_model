#ifndef _WB_INTERCONNECT
#define _WB_INTERCONNECT

#include <systemc.h>
#include "params.hpp"

SC_MODULE(wb_interconnect) {
    sc_in<bool> clk;
    // wb masters
    sc_port<sc_signal_in_if<uint>, NUM_MASTERS>  wbs_addr_i;
    sc_port<sc_signal_in_if<float>, NUM_MASTERS>  wbs_data_i;
    sc_port<sc_signal_out_if<float>, NUM_MASTERS> wbs_data_o;
    sc_port<sc_signal_in_if<bool>, NUM_MASTERS>  wbs_we_i;
    sc_port<sc_signal_in_if<bool>, NUM_MASTERS>  wbs_stb_i;
    sc_port<sc_signal_out_if<bool>, NUM_MASTERS>  wbs_ack_o;
    // wb slaves
    sc_port<sc_signal_out_if<uint>, NUM_SLAVES> wbm_addr_o;
    sc_port<sc_signal_out_if<float>, NUM_SLAVES> wbm_data_o;
    sc_port<sc_signal_in_if<float>, NUM_SLAVES>  wbm_data_i;
    sc_port<sc_signal_out_if<bool>, NUM_SLAVES> wbm_we_o;
    sc_port<sc_signal_out_if<bool>, NUM_SLAVES> wbm_stb_o;
    sc_port<sc_signal_in_if<bool>, NUM_SLAVES>  wbm_ack_i;


    SC_HAS_PROCESS(wb_interconnect);

    void find_master();
    void pass_sel_slave();
    void pass_stb();
    void pass_we();
    void pass_addr();
    void pass_data_m();
    void pass_ack();
    void pass_data_s();

    wb_interconnect(sc_module_name name);
    ~wb_interconnect();
    sc_signal<uint> sel_slave;

    private:
    enum {
        IDLE = 0,
        TRANSFER = 1 
    } state;
    
    sc_signal<uint> act_master;
    sc_signal<uint> master_idx;
};

#endif