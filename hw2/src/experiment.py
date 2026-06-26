import os
import subprocess
import pandas as pd
import glob
from pathlib import Path
import concurrent.futures

# config
C_VALUES = [0.985] # cooling rates
K_VALUES = [30] # multipliers
ITERATIONS_PER_INSTANCE = 200 

# data
DATASETS = [
    "data/wuf20-91/wuf20-91-M",
    "data/wuf20-91/wuf20-91-N",
    "data/wuf20-91/wuf20-91-Q",
    "data/wuf20-91/wuf20-91-R",

    "data/wuf50-218/wuf50-218-M",
    "data/wuf50-218/wuf50-218-N",
    "data/wuf50-218/wuf50-218-Q",
    "data/wuf50-218/wuf50-218-R",

    "data/wuf75-325/wuf75-325-M",
    "data/wuf75-325/wuf75-325-N",
    "data/wuf75-325/wuf75-325-Q",
    "data/wuf75-325/wuf75-325-R",
]

def load_opt_data(dataset_path):
    dataset_name = os.path.basename(dataset_path)
    
    opt_file = None
    target_name = f"{dataset_name}-opt.dat"
    
    for root, dirs, files in os.walk("data"):
        if target_name in files:
            opt_file = os.path.join(root, target_name)
            break

    opt_data = {}
    with open(opt_file, 'r') as f:
        for line in f:
            parts = line.strip().split()
            if len(parts) >= 2:
                name = parts[0]
                try:
                    weight = int(parts[1])
                    opt_data[name] = weight
                except ValueError:
                    continue
    return opt_data

def get_num_vars(filepath):
    try:
        with open(filepath, 'r') as f:
            for line in f:
                line = line.strip()
                if line.startswith('p mwcnf'):
                    parts = line.split()
                    if len(parts) >= 3:
                        return int(parts[2])
    except Exception as e:
        print(f"Error reading variables from {filepath}: {e}")
    return 0

def run_solver(filepath, c, n):
    try:
        result = subprocess.run(
            ['./sasat', '-c', str(c), '-n', str(n), filepath],
            capture_output=True,
            text=True,
            check=True
        )
        output = result.stdout.strip()

        # parsign output, expecting "filename weight assignment ... iters" or "filename INVALID"
        parts = output.split()
        if parts[1] == "INVALID":
            return 0, 0, False
        
        weight = int(parts[1])
        iters = int(parts[-1])
        return weight, iters, True
        
    except subprocess.CalledProcessError as e:
        print(f"Error running solver on {filepath}: {e}")
        return 0, 0, False
    except Exception as e:
        print(f"Unexpected error on {filepath}: {e}")
        return 0, 0, False

def process_instance(args):
    instance_file, c, multiplier, iteration_num = args
    num_vars = get_num_vars(instance_file)
    weight, iters, valid = run_solver(instance_file, c, num_vars * multiplier)
    return instance_file, weight, iters, valid

def main():
    results = []

    for dataset in DATASETS:
        if not os.path.exists(dataset):
            print(f"Dataset path not found: {dataset}")
            continue
            
        print(f"Processing dataset: {dataset}")
        opt_data = load_opt_data(dataset)
        
        # finding all .mwcnf files
        instance_files = glob.glob(os.path.join(dataset, "*.mwcnf"))
        total_instances = len(instance_files)
        
        for k in K_VALUES:
            for c in C_VALUES:
                print(f"Running k={k}, c={c}...")
                
                optimal_found_count = 0
                total_iters = 0
                valid_solutions = 0
                
                # preparing arguments for parallel execution
                tasks = [(f, c, k, i) for f in instance_files for i in range(ITERATIONS_PER_INSTANCE)]
                
                with concurrent.futures.ProcessPoolExecutor() as executor:
                    results_iterator = executor.map(process_instance, tasks)
                    
                    for instance_file, weight, iters, valid in results_iterator:
                        if valid:
                            total_iters += iters
                            valid_solutions += 1
                            
                            # checking against optimum
                            name = Path(instance_file).stem
                            # matching naming convention of opt data
                            if name.startswith('wuf'):
                                name = name[1:]
                            
                            if name in opt_data:
                                opt_weight = opt_data[name]

                                if weight == opt_weight:
                                    optimal_found_count += 1
                
                avg_iters = total_iters / valid_solutions if valid_solutions > 0 else 0
                opt_percentage = (optimal_found_count / (total_instances * ITERATIONS_PER_INSTANCE) * 100) if total_instances > 0 else 0
                
                results.append({
                    "Dataset": os.path.basename(dataset),
                    "k": k,
                    "c": c,
                    "Optimal %": f"{opt_percentage:.1f}%",
                    "Avg Iters": f"{avg_iters:.0f}"
                })

    print("Experiments done")

    # displaying results
    df = pd.DataFrame(results)
    pd.set_option('display.max_rows', None)
    print(df)

if __name__ == "__main__":
    main()
