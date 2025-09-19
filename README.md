# Synthetic PCP Generator

A C program that generates synthetic Performance Co-Pilot (PCP) archives with realistic system performance data for testing and development purposes.

## Overview

The **Synthetic PCP Generator** creates PCP archives using the native PMI (PCP Import) C API, generating realistic performance metrics that simulate different system states. This tool is designed for:

- **Testing ROS (Resource Optimization Service) recommendations**
- **Development and validation of performance analysis tools**
- **Creating reproducible test datasets**
- **Benchmarking system monitoring solutions**

## Features

- ✅ **Native PCP Archive Generation** - Uses PMI C API for optimal performance
- ✅ **Four System State Patterns** - Simulates different utilization scenarios
- ✅ **Realistic Metrics** - CPU, Memory, PSI (Pressure Stall Information), and Disk I/O
- ✅ **Lightweight & Fast** - C implementation for minimal overhead
- ✅ **Self-contained** - No external dependencies except PCP libraries

## System State Patterns

| Pattern | CPU Usage | Memory Usage | PSI Pressure | Use Case |
|---------|-----------|--------------|--------------|-----------|
| **idle** | ~0.15% | ~0.1% used | None | Test downsizing recommendations |
| **optimized** | ~50% | ~36.4% used | None | Test balanced system scenarios |
| **under_pressure** | ~10% | ~12.2% used | High | Test pressure detection |
| **undersized** | ~90% | ~96.9% used | High | Test scaling recommendations |

## Requirements

### System Dependencies
```bash
# Red Hat/CentOS/Fedora
sudo dnf install pcp-devel pcp-import-devel

# Ubuntu/Debian  
sudo apt-get install libpcp3-dev libpcp-import1-dev

# Build tools
sudo dnf install gcc make  # or equivalent for your distro
```

### PCP Services
```bash
# Enable PCP (optional, only needed for live metrics)
sudo systemctl enable pmcd
sudo systemctl start pmcd
```

## Compilation

### Quick Compile
```bash
gcc -o synthetic-pcp-generator synthetic-pcp-generator.c -lpcp -lpcp_import
```

### With Debug Information
```bash
gcc -g -O0 -o synthetic-pcp-generator synthetic-pcp-generator.c -lpcp -lpcp_import
```

### Optimized Build
```bash
gcc -O3 -o synthetic-pcp-generator synthetic-pcp-generator.c -lpcp -lpcp_import
```

### Make Executable
```bash
chmod +x synthetic-pcp-generator
```

## Usage

### Basic Syntax
```bash
./synthetic-pcp-generator <archive_name> [pattern]
```

### Help
```bash
./synthetic-pcp-generator --help
```

### Examples

#### Generate Default Archive (Undersized Pattern)
```bash
./synthetic-pcp-generator my_test_archive
```

#### Generate Specific System States
```bash
# Create idle system simulation
./synthetic-pcp-generator idle_system idle

# Create optimized system simulation  
./synthetic-pcp-generator balanced_system optimized

# Create pressure simulation
./synthetic-pcp-generator pressure_test under_pressure

# Create high utilization simulation
./synthetic-pcp-generator busy_system undersized
```

### Output Files

Each run generates three files:
- `<archive_name>.0` - PCP data archive
- `<archive_name>.index` - Archive index file  
- `<archive_name>.meta` - Metadata file

Example:
```bash
$ ./synthetic-pcp-generator test_archive idle
🔧 Creating PCP archive: test_archive
📊 Using pattern: idle
📈 Metrics:
  - CPU idle ratio: 1.997
  - Memory available: 825040 KB
  - PSI CPU: 0.060
  - PSI Memory: 0.000/0.000
  - PSI I/O: 0.000/0.000
✅ Archive created: test_archive.{0,index,meta}
📊 Pattern: idle with realistic metrics

$ ls -la test_archive.*
-rw-r--r--. 1 user user 2368 Jan 15 10:30 test_archive.0
-rw-r--r--. 1 user user  872 Jan 15 10:30 test_archive.index  
-rw-r--r--. 1 user user 1537 Jan 15 10:30 test_archive.meta
```

## Generated Metrics

The synthetic PCP archives contain the following metrics:

### System Information
- `hinv.ncpu` - Number of CPUs (2)
- `mem.physmem` - Total physical memory (825740 KB)

### CPU Metrics
- `kernel.all.cpu.idle` - CPU idle time counter
- Values vary by pattern to simulate different utilization levels

### Memory Metrics
- `mem.util.available` - Available memory
- Varies by pattern: 825040KB (idle) to 25040KB (undersized)

### Pressure Stall Information (PSI)
- `kernel.all.pressure.cpu.some.avg` - CPU pressure average
- `kernel.all.pressure.memory.some.avg` - Memory pressure (some processes)
- `kernel.all.pressure.memory.full.avg` - Memory pressure (all processes)  
- `kernel.all.pressure.io.some.avg` - I/O pressure (some processes)
- `kernel.all.pressure.io.full.avg` - I/O pressure (all processes)

### Disk Metrics
- `disk.dev.total` - Total disk operations for device "xvda"

### Time Series Data
- Generates 5 data points spanning 20 minutes (5-minute intervals)
- Uses realistic timestamp progression

## Integration

### With Synthetic Insights Generator (Python)
```bash
# The C program is automatically called by the Python orchestrator
./synthetic-insights-generator.py input_archive.tar.gz --pattern idle
```

### Direct PCP Analysis
```bash
# View generated data
pminfo -a test_archive
pmval -a test_archive kernel.all.cpu.idle
pmdumptext -a test_archive -t 5m
```

### Archive Processing
```bash
# Compress archives for storage
xz test_archive.0 test_archive.meta

# Analyze with standard PCP tools
pmstat -a test_archive
pmiostat -a test_archive  
```

## Pattern Details

### Idle System
- **CPU**: Nearly 100% idle (1.997 ratio)
- **Memory**: 99.9% available (825040/825740 KB)
- **PSI**: All pressure metrics at 0.000
- **Use**: Test downsizing recommendations

### Optimized System  
- **CPU**: Balanced 50% usage (0.997 idle ratio)
- **Memory**: 63.6% available (525040 KB)
- **PSI**: Minimal pressure (0.060 CPU)
- **Use**: Validate optimal performance scenarios

### Under Pressure System
- **CPU**: Light usage but high pressure (1.797 idle, 21.060 PSI)
- **Memory**: Good availability but pressure signals
- **PSI**: High across CPU/Memory/IO (21.0-210.0 range)  
- **Use**: Test pressure detection algorithms

### Undersized System
- **CPU**: High utilization (0.197 idle = ~90% used)
- **Memory**: Very low availability (25040 KB = ~3% available)
- **PSI**: Maximum pressure across all metrics
- **Use**: Test scaling/upgrade recommendations

## Troubleshooting

### Compilation Issues
```bash
# Missing PCP headers
sudo dnf install pcp-devel pcp-import-devel

# Missing libraries  
sudo dnf install pcp-libs

# Check PCP installation
rpm -qa | grep pcp
```

### Runtime Issues
```bash
# Check PCP is installed
pminfo hinv.ncpu

# Verify permissions
ls -la synthetic-pcp-generator
chmod +x synthetic-pcp-generator

# Debug mode
./synthetic-pcp-generator test debug 2>&1 | less
```

### Archive Validation
```bash
# Check archive integrity
pminfo -a generated_archive

# View metrics
pmdumptext -a generated_archive -t 5m

# Compare archives
pmdiff archive1 archive2
```

## Development

### Modifying Patterns
Edit the `patterns[]` array in `synthetic-pcp-generator.c`:
```c
system_pattern_t patterns[] = {
    {
        .name = "custom",
        .cpu_idle_base = 0.500,    // 50% CPU usage
        .mem_available = 400000.0, // 400MB available
        .psi_cpu = 10.0,          // Moderate pressure
        // ... other fields
    }
};
```

### Adding Metrics
1. Define new PMIDs: `pmid_new_metric = pmID_build(60, 0, 11);`
2. Add metric definition: `pmiAddMetric("metric.name", pmid_new_metric, ...)`
3. Add data points: `pmiPutValue("metric.name", instance, value)`

### Debug Mode
```c
// Enable debug output
#define DEBUG 1

// Add debug prints
#ifdef DEBUG
    fprintf(stderr, "DEBUG: CPU idle counter = %llu\n", cpu_idle_counter);
#endif
```

## Files

- `synthetic-pcp-generator.c` - Main C source code
- `synthetic-pcp-generator` - Compiled binary
- `README_synthetic-pcp-generator.md` - This documentation

## License

This tool is part of the ROS (Resource Optimization Service) project.

## Related Tools

- **synthetic-insights-generator.py** - Python orchestrator for full Insights archive processing
- **PCP Tools** - `pminfo`, `pmval`, `pmdumptext` for archive analysis  
- **ROS Engine** - Consumes generated archives for recommendation testing

---

