/*
 * Create PCP archive using native PMI C API - All System States Support
 * Supports: idle, optimized, under_pressure, undersized patterns
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <pcp/pmapi.h>
#include <pcp/import.h>

typedef struct {
    char *name;
    double cpu_idle_base;      // Base idle ratio 
    double mem_available;      // Available memory in KB
    double psi_cpu;           // CPU pressure
    double psi_memory_some;   // Memory pressure (some)
    double psi_memory_full;   // Memory pressure (full)  
    double psi_io_some;       // IO pressure (some)
    double psi_io_full;       // IO pressure (full)
    double disk_io;           // Disk I/O rate
} system_pattern_t;

// Define all system state patterns
system_pattern_t patterns[] = {
    {
        .name = "idle",
        .cpu_idle_base = 1.997,      // ~0.15% CPU usage (very idle)
        .mem_available = 825040.0,   // ~99.9% memory free 
        .psi_cpu = 0.060,
        .psi_memory_some = 0.000,
        .psi_memory_full = 0.000,
        .psi_io_some = 0.000,
        .psi_io_full = 0.000,
        .disk_io = 0.314
    },
    {
        .name = "optimized", 
        .cpu_idle_base = 0.997,      // ~50% CPU usage (balanced)
        .mem_available = 525040.0,   // ~63.6% memory free
        .psi_cpu = 0.060,
        .psi_memory_some = 0.000,
        .psi_memory_full = 0.000,
        .psi_io_some = 0.000,
        .psi_io_full = 0.000,
        .disk_io = 0.314
    },
    {
        .name = "under_pressure",
        .cpu_idle_base = 1.797,      // ~10% CPU usage (moderate with pressure)
        .mem_available = 725040.0,   // ~87.8% memory free
        .psi_cpu = 21.060,
        .psi_memory_some = 21.000,
        .psi_memory_full = 21.000,
        .psi_io_some = 210.000,
        .psi_io_full = 21.000,
        .disk_io = 0.314
    },
    {
        .name = "undersized",
        .cpu_idle_base = 0.197,      // ~90% CPU usage (high utilization)
        .mem_available = 25040.0,    // ~96.9% memory usage  
        .psi_cpu = 21.060,
        .psi_memory_some = 21.000,
        .psi_memory_full = 21.000,
        .psi_io_some = 210.000,
        .psi_io_full = 21.000,
        .disk_io = 0.314
    }
};

int get_pattern_index(const char *pattern_name)
{
    int num_patterns = sizeof(patterns) / sizeof(patterns[0]);
    
    for (int i = 0; i < num_patterns; i++) {
        if (strcmp(patterns[i].name, pattern_name) == 0) {
            return i;
        }
    }
    
    return -1; // Pattern not found
}

void print_usage(const char *prog_name)
{
    printf("Usage: %s <archive_name> [pattern]\n", prog_name);
    printf("Patterns:\n");
    printf("  idle        - Very low utilization (~0.15%% CPU, ~99.9%% memory free)\n");
    printf("  optimized   - Balanced utilization (~50%% CPU, ~63.6%% memory free)\n");
    printf("  under_pressure - Moderate utilization with high pressure\n");
    printf("  undersized  - High utilization (~90%% CPU, ~96.9%% memory usage)\n");
    printf("\nDefault pattern: undersized\n");
}

int main(int argc, char *argv[])
{
    int sts;
    char *archive = "synthetic_native";
    char *pattern_name = "undersized"; // Default pattern
    int pattern_idx;
    system_pattern_t *pattern;
    pmInDom disk_indom, psi_indom;
    pmID pmid_ncpu, pmid_cpu_idle, pmid_physmem, pmid_available, pmid_disk;
    pmID pmid_psi_cpu, pmid_psi_mem_some, pmid_psi_mem_full, pmid_psi_io_some, pmid_psi_io_full;
    int i;
    time_t now;
    __uint64_t cpu_idle_counter = 0;
    __uint64_t disk_counter = 0;
    
    // Parse command line arguments
    if (argc > 1) {
        archive = argv[1];
    }
    if (argc > 2) {
        pattern_name = argv[2];
    }
    
    if (argc > 3 || (argc == 2 && strcmp(argv[1], "--help") == 0)) {
        print_usage(argv[0]);
        exit(argc > 3 ? 1 : 0);
    }
    
    // Get pattern
    pattern_idx = get_pattern_index(pattern_name);
    if (pattern_idx < 0) {
        fprintf(stderr, "Error: Unknown pattern '%s'\n\n", pattern_name);
        print_usage(argv[0]);
        exit(1);
    }
    
    pattern = &patterns[pattern_idx];
    
    printf("🔧 Creating PCP archive: %s\n", archive);
    printf("📊 Using pattern: %s\n", pattern->name);
    printf("📈 Metrics:\n");
    printf("  - CPU idle ratio: %.3f\n", pattern->cpu_idle_base);
    printf("  - Memory available: %.0f KB\n", pattern->mem_available);
    printf("  - PSI CPU: %.3f\n", pattern->psi_cpu);
    printf("  - PSI Memory: %.3f/%.3f\n", pattern->psi_memory_some, pattern->psi_memory_full);
    printf("  - PSI I/O: %.3f/%.3f\n", pattern->psi_io_some, pattern->psi_io_full);
    
    /* Initialize PMI context */
    if ((sts = pmiStart(archive, 0)) < 0) {
        fprintf(stderr, "pmiStart failed: %s\n", pmiErrStr(sts));
        exit(1);
    }
    
    /* Set metadata */
    if ((sts = pmiSetHostname("pmi-all-states-host")) < 0) {
        fprintf(stderr, "pmiSetHostname failed: %s\n", pmiErrStr(sts));
        exit(1);
    }
    
    if ((sts = pmiSetTimezone("UTC")) < 0) {
        fprintf(stderr, "pmiSetTimezone failed: %s\n", pmiErrStr(sts));
        exit(1);
    }
    
    /* Create PMIDs */
    pmid_ncpu = pmID_build(60, 0, 1);
    pmid_cpu_idle = pmID_build(60, 0, 2);  
    pmid_physmem = pmID_build(60, 0, 3);
    pmid_available = pmID_build(60, 0, 4);
    pmid_disk = pmID_build(60, 0, 5);
    pmid_psi_cpu = pmID_build(60, 0, 6);
    pmid_psi_mem_some = pmID_build(60, 0, 7);
    pmid_psi_mem_full = pmID_build(60, 0, 8);
    pmid_psi_io_some = pmID_build(60, 0, 9);
    pmid_psi_io_full = pmID_build(60, 0, 10);
    
    /* SINGULAR METRICS - use PM_INDOM_NULL */
    sts = pmiAddMetric("hinv.ncpu", pmid_ncpu, PM_TYPE_U32, PM_INDOM_NULL, 
                       PM_SEM_DISCRETE, pmiUnits(0,0,0,0,0,0));
    if (sts < 0) {
        fprintf(stderr, "pmiAddMetric hinv.ncpu failed: %s\n", pmiErrStr(sts));
        exit(1);
    }
    
    sts = pmiAddMetric("kernel.all.cpu.idle", pmid_cpu_idle, PM_TYPE_U64, PM_INDOM_NULL,
                       PM_SEM_COUNTER, pmiUnits(0,1,0,0,PM_TIME_MSEC,0));
    if (sts < 0) {
        fprintf(stderr, "pmiAddMetric cpu.idle failed: %s\n", pmiErrStr(sts));
        exit(1);
    }
    
    sts = pmiAddMetric("mem.physmem", pmid_physmem, PM_TYPE_U64, PM_INDOM_NULL,
                       PM_SEM_DISCRETE, pmiUnits(1,0,0,PM_SPACE_KBYTE,0,0));
    if (sts < 0) {
        fprintf(stderr, "pmiAddMetric mem.physmem failed: %s\n", pmiErrStr(sts));
        exit(1);
    }
    
    sts = pmiAddMetric("mem.util.available", pmid_available, PM_TYPE_U64, PM_INDOM_NULL,
                       PM_SEM_INSTANT, pmiUnits(1,0,0,PM_SPACE_KBYTE,0,0));
    if (sts < 0) {
        fprintf(stderr, "pmiAddMetric mem.available failed: %s\n", pmiErrStr(sts));
        exit(1);
    }
    
    /* PSI INSTANCE DOMAIN - create time interval domain for PSI metrics */
    psi_indom = pmInDom_build(60, 2);
    
    /* PSI METRICS - with time interval instances */
    sts = pmiAddMetric("kernel.all.pressure.cpu.some.avg", pmid_psi_cpu, PM_TYPE_FLOAT, psi_indom,
                       PM_SEM_INSTANT, pmiUnits(0,0,0,0,0,0));
    if (sts < 0) {
        fprintf(stderr, "pmiAddMetric psi.cpu failed: %s\n", pmiErrStr(sts));
        exit(1);
    }
    
    sts = pmiAddMetric("kernel.all.pressure.memory.some.avg", pmid_psi_mem_some, PM_TYPE_FLOAT, psi_indom,
                       PM_SEM_INSTANT, pmiUnits(0,0,0,0,0,0));
    if (sts < 0) {
        fprintf(stderr, "pmiAddMetric psi.memory.some failed: %s\n", pmiErrStr(sts));
        exit(1);
    }
    
    sts = pmiAddMetric("kernel.all.pressure.memory.full.avg", pmid_psi_mem_full, PM_TYPE_FLOAT, psi_indom,
                       PM_SEM_INSTANT, pmiUnits(0,0,0,0,0,0));
    if (sts < 0) {
        fprintf(stderr, "pmiAddMetric psi.memory.full failed: %s\n", pmiErrStr(sts));
        exit(1);
    }
    
    sts = pmiAddMetric("kernel.all.pressure.io.some.avg", pmid_psi_io_some, PM_TYPE_FLOAT, psi_indom,
                       PM_SEM_INSTANT, pmiUnits(0,0,0,0,0,0));
    if (sts < 0) {
        fprintf(stderr, "pmiAddMetric psi.io.some failed: %s\n", pmiErrStr(sts));
        exit(1);
    }
    
    sts = pmiAddMetric("kernel.all.pressure.io.full.avg", pmid_psi_io_full, PM_TYPE_FLOAT, psi_indom,
                       PM_SEM_INSTANT, pmiUnits(0,0,0,0,0,0));
    if (sts < 0) {
        fprintf(stderr, "pmiAddMetric psi.io.full failed: %s\n", pmiErrStr(sts));
        exit(1);
    }
    
    /* Add "1 minute" instance to PSI domain */
    sts = pmiAddInstance(psi_indom, "1 minute", 0);
    if (sts < 0) {
        fprintf(stderr, "pmiAddInstance 1 minute failed: %s\n", pmiErrStr(sts));
        exit(1);
    }
    
    /* NON-SINGULAR METRIC - create instance domain */
    disk_indom = pmInDom_build(60, 1);
    
    sts = pmiAddMetric("disk.dev.total", pmid_disk, PM_TYPE_U64, disk_indom,
                       PM_SEM_COUNTER, pmiUnits(0,0,1,0,0,PM_COUNT_ONE));
    if (sts < 0) {
        fprintf(stderr, "pmiAddMetric disk.dev.total failed: %s\n", pmiErrStr(sts));
        exit(1);
    }
    
    sts = pmiAddInstance(disk_indom, "xvda", 0);
    if (sts < 0) {
        fprintf(stderr, "pmiAddInstance xvda failed: %s\n", pmiErrStr(sts));
        exit(1);
    }
    
    /* Generate samples */
    time(&now);
    
    for (i = 0; i < 5; i++) {
        /* Update counters based on pattern */
        cpu_idle_counter += (unsigned long)(pattern->cpu_idle_base * 300 * 1000);
        disk_counter += (unsigned long)(pattern->disk_io * 300);
        
        /* Put values for SINGULAR metrics (NULL instance) */
        sts = pmiPutValue("hinv.ncpu", NULL, "2");
        if (sts < 0) {
            fprintf(stderr, "pmiPutValue hinv.ncpu failed: %s\n", pmiErrStr(sts));
            exit(1);
        }
        
        char cpu_str[64], disk_str[64], mem_str[64];
        char psi_cpu_str[32], psi_mem_some_str[32], psi_mem_full_str[32];
        char psi_io_some_str[32], psi_io_full_str[32];
        
        snprintf(cpu_str, sizeof(cpu_str), "%llu", (unsigned long long)cpu_idle_counter);
        snprintf(disk_str, sizeof(disk_str), "%llu", (unsigned long long)disk_counter);
        snprintf(mem_str, sizeof(mem_str), "%.0f", pattern->mem_available);
        
        snprintf(psi_cpu_str, sizeof(psi_cpu_str), "%.3f", pattern->psi_cpu);
        snprintf(psi_mem_some_str, sizeof(psi_mem_some_str), "%.3f", pattern->psi_memory_some);
        snprintf(psi_mem_full_str, sizeof(psi_mem_full_str), "%.3f", pattern->psi_memory_full);
        snprintf(psi_io_some_str, sizeof(psi_io_some_str), "%.3f", pattern->psi_io_some);
        snprintf(psi_io_full_str, sizeof(psi_io_full_str), "%.3f", pattern->psi_io_full);
        
        sts = pmiPutValue("kernel.all.cpu.idle", NULL, cpu_str);
        if (sts < 0) {
            fprintf(stderr, "pmiPutValue cpu.idle failed: %s\n", pmiErrStr(sts));
            exit(1);
        }
        
        sts = pmiPutValue("mem.physmem", NULL, "825740");
        if (sts < 0) {
            fprintf(stderr, "pmiPutValue mem.physmem failed: %s\n", pmiErrStr(sts));
            exit(1);
        }
        
        sts = pmiPutValue("mem.util.available", NULL, mem_str);
        if (sts < 0) {
            fprintf(stderr, "pmiPutValue mem.available failed: %s\n", pmiErrStr(sts));
            exit(1);
        }
        
        /* PSI metrics */
        sts = pmiPutValue("kernel.all.pressure.cpu.some.avg", "1 minute", psi_cpu_str);
        if (sts < 0) {
            fprintf(stderr, "pmiPutValue psi.cpu failed: %s\n", pmiErrStr(sts));
            exit(1);
        }
        
        sts = pmiPutValue("kernel.all.pressure.memory.some.avg", "1 minute", psi_mem_some_str);
        if (sts < 0) {
            fprintf(stderr, "pmiPutValue psi.memory.some failed: %s\n", pmiErrStr(sts));
            exit(1);
        }
        
        sts = pmiPutValue("kernel.all.pressure.memory.full.avg", "1 minute", psi_mem_full_str);
        if (sts < 0) {
            fprintf(stderr, "pmiPutValue psi.memory.full failed: %s\n", pmiErrStr(sts));
            exit(1);
        }
        
        sts = pmiPutValue("kernel.all.pressure.io.some.avg", "1 minute", psi_io_some_str);
        if (sts < 0) {
            fprintf(stderr, "pmiPutValue psi.io.some failed: %s\n", pmiErrStr(sts));
            exit(1);
        }
        
        sts = pmiPutValue("kernel.all.pressure.io.full.avg", "1 minute", psi_io_full_str);
        if (sts < 0) {
            fprintf(stderr, "pmiPutValue psi.io.full failed: %s\n", pmiErrStr(sts));
            exit(1);
        }
        
        /* Put value for NON-SINGULAR metric (with instance) */
        sts = pmiPutValue("disk.dev.total", "xvda", disk_str);
        if (sts < 0) {
            fprintf(stderr, "pmiPutValue disk.dev.total failed: %s\n", pmiErrStr(sts));
            exit(1);
        }
        
        /* Write sample */
        sts = pmiWrite(now + (i * 300), 0);
        if (sts < 0) {
            fprintf(stderr, "pmiWrite failed: %s\n", pmiErrStr(sts));
            exit(1);
        }
    }
    
    /* Finalize */
    sts = pmiEnd();
    if (sts < 0) {
        fprintf(stderr, "pmiEnd failed: %s\n", pmiErrStr(sts));
        exit(1);
    }
    
    printf("✅ Archive created: %s.{0,index,meta}\n", archive);
    printf("📊 Pattern: %s with realistic metrics\n", pattern->name);
    
    return 0;
}
