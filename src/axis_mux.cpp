#include "axis_mux.hpp"
#include "params.hpp"
#include <cmath>
#include <cstring>

axis_mux_mem::axis_mux_mem(sc_module_name name) :
    sc_module(name),
    clk("clk"),
    s_axis_tdata_i("s_axis_tdata_i"),
    s_axis_tvalid_i("s_axis_tvalid_i"),
    s_axis_tready_o("s_axis_tready_o"),
    s_axis_tlast_i("s_axis_tlast_i"),
    m_axis_tdata_o("m_axis_tdata_o"),
    m_axis_tvalid_o("m_axis_tvalid_o"),
    m_axis_tready_i("m_axis_tready_i"),
    m_axis_tlast_o("m_axis_tlast_o")
{

    m_axis_tdata_o.initialize(0);
    m_axis_tvalid_o.initialize(0);
    m_axis_tlast_o.initialize(0);

    SC_METHOD(main_proc);
    for (int i = 0; i < NUM_PE; ++i) {
        mem_idx[i] = i;
    }
    sensitive << clk.pos();
}

axis_mux_mem::~axis_mux_mem() { }

bool axis_mux_mem::any_tvalid() {
    for (int i = 0; i < NUM_PE; ++i) {
        if (s_axis_tvalid_i[i]->read()) return true;
    };
    return false;
}

void axis_mux_mem::main_proc() {
    if (state == FIND_MASTER && any_tvalid()) {
        m_axis_tvalid_o->write(0);
        m_axis_tdata_o.write(0);
        m_axis_tlast_o->write(0);
        bool source_found = false;
        master_idx = grant;
        for (size_t n = 0; n < NUM_PE && !source_found; ++n) {
            if (s_axis_tvalid_i[master_idx]->read()) {
                source_found = true;
                state = GET_DATA;
                grant = master_idx;
            }
            master_idx = (master_idx + 1) % NUM_PE;
        }
    } else if (state == GET_DATA) {
        s_axis_tready_o[grant]->write(1);
        if (s_axis_tvalid_i[grant]->read() && s_axis_tready_o[grant]->read()) {
            std::cout << "[" << sc_time_stamp() << "] ";
            printf("Received %.2f from PE_%d. Put at %d\n", s_axis_tdata_i[grant]->read(),grant, mem_idx[grant]);
            mem[mem_idx[grant]] += s_axis_tdata_i[grant]->read();
            mem_idx[grant] += NUM_PE;
            if (s_axis_tlast_i[grant]->read()) {
                last_cnt++;
                s_axis_tready_o[grant]->write(0);
                mem_idx[grant] = grant;
                std::cout << "[" << sc_time_stamp() << "] Mux mem:" << "\n";
                print_mem(4);
                grant = (grant + 1) % NUM_PE;
                state = IS_LAST;
            }
        }
    } else if (state == IS_LAST) {
        if (last_cnt == layers[current_layer] * NUM_PE) {
            last_cnt = 0;
            state = ACTIVATE;
        } else {
            state = FIND_MASTER;
        }
    } else if (state == ACTIVATE) {
        printf("ready to activate\n");
        for (int i = 0; i < layers[current_layer + 1]; ++i) {
            mem[i] = 1.0 / (1.0 + std::exp(-mem[i]));
        }
        print_mem(4);
        state = SEND_OUTPUT;
    } else if (state == SEND_OUTPUT) {
        m_axis_tdata_o->write(mem[s_idx]);
        m_axis_tvalid_o->write(true);
        if (m_axis_tvalid_o->read() && m_axis_tready_i->read()) {
            s_idx += 1;
            m_axis_tdata_o->write(mem[s_idx]);
            if (s_idx == layers[current_layer+1]-1) {
                m_axis_tlast_o->write(true);
                s_idx = 0;
                state = FIND_MASTER;
                current_layer++;
                memset(mem, 0, sizeof(mem));
            }
        }
    }
}

void axis_mux_mem::print_mem(unsigned int n) {
    for (size_t i = 0; i < n; ++i) {
        for (size_t j = 0; j < n; ++j) {
            printf("%.2f ", mem[i*n+j]);
        }
        printf("\n");
    }
    printf("\n");
}