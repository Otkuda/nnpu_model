#include "wb_interconnect.hpp"
#include "params.hpp"
#include <sysc/kernel/sc_module.h>

wb_interconnect::wb_interconnect(sc_module_name name)
    : sc_module(name),
    clk("clk"),
    wbs_addr_i("wbs_addr_i"),
    wbs_data_i("wbs_data_i"),
    wbs_data_o("wbs_data_o"),
    wbs_we_i("wbs_we_i"),
    wbs_stb_i("wbs_stb_i"),
    wbs_ack_o("wbs_ack_o"),
    wbm_addr_o("wbm_addr_o"),
    wbm_data_o("wbm_data_o"),
    wbm_data_i("wbm_data_i"),
    wbm_we_o("wbm_we_o"),
    wbm_stb_o("wbm_stb_o"),
    wbm_ack_i("wbm_ack_i")
    {

    SC_METHOD(find_master);
    sensitive << clk.pos();

    SC_METHOD(pass_sel_slave);
    sensitive << act_master << wbs_addr_i;

    SC_METHOD(pass_stb);
    sensitive << sel_slave << wbs_stb_i;

    SC_METHOD(pass_we);
    sensitive << sel_slave << wbs_we_i;

    SC_METHOD(pass_addr);
    sensitive << sel_slave << wbs_addr_i;

    SC_METHOD(pass_data_m);
    sensitive << sel_slave << wbs_data_i;

    SC_METHOD(pass_ack);
    sensitive << sel_slave << wbm_ack_i;

    SC_METHOD(pass_data_s);
    sensitive << sel_slave << wbm_data_i;

    state = IDLE;
}

// TODO MASTER COMMUTATION
void wb_interconnect::pass_sel_slave() {
    sel_slave.write((wbs_addr_i[0]->read() & 0xffff0000) >> 16);
}

void wb_interconnect::pass_stb() {
    wbm_stb_o[0]->write(0);
    // wbm_stb_o[1]->write(0);
    wbm_stb_o[sel_slave.read()]->write(wbs_stb_i[0]->read());
}

void wb_interconnect::pass_we() {
    wbm_we_o[0]->write(0);
    // wbm_we_o[1]->write(0);
    wbm_we_o[sel_slave.read()]->write(wbs_we_i[0]->read());
}

void wb_interconnect::pass_addr() {
    wbm_addr_o[0]->write(0);
    // wbm_addr_o[1]->write(0);
    wbm_addr_o[sel_slave.read()]->write(wbs_addr_i[0]->read() & 0x0000ffff);
}

void wb_interconnect::pass_data_m() {
    wbm_data_o[0]->write(0);
    // wbm_data_o[1]->write(0);
    wbm_data_o[sel_slave.read()]->write(wbs_data_i[0]->read());
}

void wb_interconnect::pass_ack() {
    wbs_ack_o[0]->write(wbm_ack_i[sel_slave.read()]->read());
}

void wb_interconnect::pass_data_s() {    
    wbs_data_o[0]->write(wbm_data_i[sel_slave.read()]->read());
}

void wb_interconnect::find_master() {
    if (state == IDLE && wbs_stb_i->read() != 0) {
        bool m_found = false;
        master_idx.write(act_master.read());
        for (size_t n = 0; n < NUM_MASTERS && !m_found; ++n) {
            if (wbs_stb_i[master_idx.read()]->read()) {
                m_found = true;
                state = TRANSFER;
                act_master.write(master_idx.read());
            }
            master_idx.write(master_idx.read() + 1 % NUM_MASTERS);
        }
    } else if (state == TRANSFER) {
        if (!wbs_stb_i[master_idx]->read()) {
            state = IDLE;
            master_idx.write(master_idx.read() + 1 % NUM_MASTERS);
        }
    }
}

wb_interconnect::~wb_interconnect() { }
