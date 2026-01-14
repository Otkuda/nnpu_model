#include "IOctrl.hpp"
#include "wb_mem.hpp"
#include "wb_interconnect.hpp"
#include "pe.hpp"
#include "axis_mux.hpp"
#include "params.hpp"
#include <cstddef>
#include <string>
#include <sysc/tracing/sc_trace.h>
#include "axis_broadcast.hpp"


int sc_main(int argc, char* argv[])
{
    IOctrl io_c("io");
    wb_mem c_mem("me");
    wb_interconnect intercon("inter");
    axis_mux_mem axis_arb("arb");
    axis_broadcast axis_broadcast_inst("broadcast");

    sc_vector<PE> pe_arr("pe", NUM_PE);

    sc_clock clk("clk", sc_time(10, SC_NS));
    
    io_c.clk(clk);
    c_mem.clk(clk);
    intercon.clk(clk);
    axis_arb.clk(clk);
    axis_broadcast_inst.clk(clk);

    for (int i = 0; i < NUM_PE; ++i) {
        pe_arr[i].clk(clk);
    }

    // IOCtrl WB bus
    sc_signal<uint>  wbm_addr_o;
    sc_signal<float> wbm_data_o;
    sc_signal<float> wbm_data_i;
    sc_signal<bool>  wbm_we_o;
    sc_signal<bool>  wbm_stb_o;
    sc_signal<bool>  wbm_ack_i;

    // Slaves' WB bus
    std::vector<sc_signal<uint>> wbs_addr_i(NUM_SLAVES);
    std::vector<sc_signal<float>> wbs_data_i(NUM_SLAVES);
    std::vector<sc_signal<float>> wbs_data_o(NUM_SLAVES);
    std::vector<sc_signal<bool>> wbs_we_i(NUM_SLAVES);
    std::vector<sc_signal<bool>> wbs_stb_i(NUM_SLAVES);
    std::vector<sc_signal<bool>> wbs_ack_o(NUM_SLAVES);

    // io -> broadcast stream
    sc_signal<float> m_axis_tdata;
    sc_signal<bool>  m_axis_tvalid;
    sc_signal<bool>  m_axis_tready;
    sc_signal<bool>  m_axis_tlast;

    // broadcast -> PEs streams
    std::vector<sc_signal<float>> br_pe_axis_tdata(NUM_PE);
    std::vector<sc_signal<bool>> br_pe_axis_tvalid(NUM_PE);
    std::vector<sc_signal<bool>> br_pe_axis_tready(NUM_PE);
    std::vector<sc_signal<bool>> br_pe_axis_tlast(NUM_PE);
    
    // PEs -> mem mux streams
    std::vector<sc_signal<float>> pe_mux_axis_tdata(NUM_PE);
    std::vector<sc_signal<bool>> pe_mux_axis_tvalid(NUM_PE);
    std::vector<sc_signal<bool>> pe_mux_axis_tready(NUM_PE);
    std::vector<sc_signal<bool>> pe_mux_axis_tlast(NUM_PE);

    sc_signal<float> m_axis_tdata_arb;
    sc_signal<bool>  m_axis_tvalid_arb;
    sc_signal<bool>  m_axis_tready_arb;
    sc_signal<bool>  m_axis_tlast_arb;
    sc_signal<bool> is_last;

    sc_signal<bool> c;
    sc_signal<bool> start;

    io_c.wbm_addr_o(wbm_addr_o);
    io_c.wbm_data_o(wbm_data_o);
    io_c.wbm_data_i(wbm_data_i);
    io_c.wbm_we_o(wbm_we_o);
    io_c.wbm_stb_o(wbm_stb_o);
    io_c.wbm_ack_i(wbm_ack_i);
    io_c.m_axis_tdata(m_axis_tdata);
    io_c.m_axis_tvalid(m_axis_tvalid);
    io_c.m_axis_tready(m_axis_tready);
    io_c.m_axis_tlast(m_axis_tlast);
    io_c.s_axis_tdata_i(m_axis_tdata_arb);
    io_c.s_axis_tvalid_i(m_axis_tvalid_arb);
    io_c.s_axis_tready_o(m_axis_tready_arb);
    io_c.s_axis_tlast_i(m_axis_tlast_arb);
    io_c.cu_signal(c);
    io_c.start_fl(start);
    
    intercon.wbs_addr_i(wbm_addr_o);
    intercon.wbs_data_i(wbm_data_o);
    intercon.wbs_data_o(wbm_data_i);
    intercon.wbs_we_i(wbm_we_o);
    intercon.wbs_stb_i(wbm_stb_o);
    intercon.wbs_ack_o(wbm_ack_i);

    // AXI-Stream broadcast connections
    axis_broadcast_inst.s_axis_tdata(m_axis_tdata);
    axis_broadcast_inst.s_axis_tvalid(m_axis_tvalid);
    axis_broadcast_inst.s_axis_tready(m_axis_tready);
    axis_broadcast_inst.s_axis_tlast(m_axis_tlast);
    for (int i = 0; i < NUM_PE; ++i) {
        axis_broadcast_inst.m_axis_tdata[i](br_pe_axis_tdata[i]);
        axis_broadcast_inst.m_axis_tvalid[i](br_pe_axis_tvalid[i]);
        axis_broadcast_inst.m_axis_tready[i](br_pe_axis_tready[i]);
        axis_broadcast_inst.m_axis_tlast[i](br_pe_axis_tlast[i]);
    }

    c_mem.wbs_addr_i(wbs_addr_i[0]);
    c_mem.wbs_data_i(wbs_data_i[0]);
    c_mem.wbs_data_o(wbs_data_o[0]);
    c_mem.wbs_we_i(wbs_we_i[0]);
    c_mem.wbs_stb_i(wbs_stb_i[0]);
    c_mem.wbs_ack_o(wbs_ack_o[0]);

    for (int i = 0; i < NUM_SLAVES; ++i) {
        intercon.wbm_addr_o(wbs_addr_i[i]);
        intercon.wbm_data_o(wbs_data_i[i]);
        intercon.wbm_data_i(wbs_data_i[i]);
        intercon.wbm_we_o(wbs_we_i[i]);
        intercon.wbm_stb_o(wbs_stb_i[i]);
        intercon.wbm_ack_i(wbs_ack_o[i]);
    }

    for (int i = 0; i < NUM_PE; ++i) {
        pe_arr[i].wbs_addr_i(wbs_addr_i[i+1]);
        pe_arr[i].wbs_data_i(wbs_data_i[i+1]);
        pe_arr[i].wbs_data_o(wbs_data_o[i+1]);
        pe_arr[i].wbs_we_i(wbs_we_i[i+1]);
        pe_arr[i].wbs_stb_i(wbs_stb_i[i+1]);
        pe_arr[i].wbs_ack_o(wbs_ack_o[i+1]);
        
        pe_arr[i].s_axis_tdata(br_pe_axis_tdata[i]);
        pe_arr[i].s_axis_tvalid(br_pe_axis_tvalid[i]);
        pe_arr[i].s_axis_tready(br_pe_axis_tready[i]);
        pe_arr[i].s_axis_tlast(br_pe_axis_tlast[i]);

        pe_arr[i].m_axis_tdata(pe_mux_axis_tdata[i]);
        pe_arr[i].m_axis_tvalid(pe_mux_axis_tvalid[i]);
        pe_arr[i].m_axis_tready(pe_mux_axis_tready[i]);
        pe_arr[i].m_axis_tlast(pe_mux_axis_tlast[i]);
    }
    
    for (int i = 0; i < NUM_PE; ++i) {
        axis_arb.s_axis_tdata_i(pe_mux_axis_tdata[i]);
        axis_arb.s_axis_tvalid_i(pe_mux_axis_tvalid[i]);
        axis_arb.s_axis_tready_o(pe_mux_axis_tready[i]);
        axis_arb.s_axis_tlast_i(pe_mux_axis_tlast[i]);
    }

    axis_arb.m_axis_tdata_o(m_axis_tdata_arb);
    axis_arb.m_axis_tvalid_o(m_axis_tvalid_arb);
    axis_arb.m_axis_tready_i(m_axis_tready_arb);
    axis_arb.m_axis_tlast_o(m_axis_tlast_arb);
    axis_arb.is_last_p(m_axis_tlast);

    sc_trace_file *wf = sc_create_vcd_trace_file("test");
    sc_trace(wf, clk, "clk");
    sc_trace(wf, wbm_addr_o, "io_addr_o"); // wb bus for io_ctrl
    sc_trace(wf, wbm_data_o, "io_data_o");
    sc_trace(wf, wbm_we_o, "io_we_o");
    sc_trace(wf, wbm_stb_o, "io_stb_o");
    sc_trace(wf, wbm_ack_i, "io_ack_i");

    sc_trace(wf, c, "ctrl");
    sc_trace(wf, start, "start");

    sc_trace(wf, wbs_addr_i[0], "mem_addr_i"); 
    sc_trace(wf, wbs_data_i[0], "mem_data_i");
    sc_trace(wf, wbs_data_o[0], "mem_data_o");
    sc_trace(wf, wbs_we_i[0], "mem_we_i");
    sc_trace(wf, wbs_stb_i[0], "mem_stb_i");
    sc_trace(wf, wbs_ack_o[0], "mem_ack_o");

    sc_trace(wf, m_axis_tdata, "io_m_tdata_o");
    sc_trace(wf, m_axis_tvalid, "io_m_tvalid_o");
    sc_trace(wf, m_axis_tready, "io_m_tready_i");
    sc_trace(wf, m_axis_tlast, "io_m_tlast_o");

    for (int i = 0; i < NUM_PE; ++i) {
        sc_trace(wf, br_pe_axis_tdata[i], "pe_tdata_" + std::to_string(i));
        sc_trace(wf, br_pe_axis_tvalid[i], "pe_tvalid_" + std::to_string(i));
        sc_trace(wf, br_pe_axis_tready[i], "pe_tready_" + std::to_string(i));
        sc_trace(wf, br_pe_axis_tlast[i], "pe_tlast_" + std::to_string(i));

        sc_trace(wf, pe_mux_axis_tdata[i], "pe_m_tdata_i_" + std::to_string(i));
        sc_trace(wf, pe_mux_axis_tvalid[i], "pe_m_tvalid_i_" + std::to_string(i));
        sc_trace(wf, pe_mux_axis_tready[i], "pe_m_tready_o_" + std::to_string(i));
        sc_trace(wf, pe_mux_axis_tlast[i], "pe_m_tlast_i_" + std::to_string(i));
    }

    sc_trace(wf, intercon.sel_slave, "sel_slave");
    sc_trace(wf, io_c.c_addr, "c_addr");

    sc_trace(wf, axis_arb.master_idx, "arb_mid");
    sc_trace(wf, axis_arb.grant, "arb_grant");

    sc_start(100, SC_NS);
    start.write(1);
    sc_start(20, SC_NS);
    start.write(0);
    sc_start(60000, SC_NS);

    sc_close_vcd_trace_file(wf);
    

    for (size_t i = 0; i < pe_arr.size(); ++i) {
        printf("\n%s:\n\tMult cycles = %d\n\tTranser cycles = %d\n\tAvg_load = %.3f\n",
            pe_arr[i].name(), pe_arr[i].mul_cnt, pe_arr[i].transfer_cnt, pe_arr[i].get_avg_load());
    }
    return(0);
    
}
