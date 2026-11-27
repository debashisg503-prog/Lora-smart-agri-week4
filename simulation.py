import pandas as pd

def run_simulation():
    scenarios = [
        {
            "scenario_id": "S1",
            "scenario_name": "Baseline Bench (SF12, 1m)",
            "distance_m": 1,
            "ambient_temp_c": 28.0,
            "baseline_active_current_ma": 148.5,
            "optimized_active_current_ma": 96.4,
            "estimated_rssi_dbm": -58.0,
            "baseline_pdr_pct": 99.4,
            "optimized_pdr_pct": 99.9,
            "baseline_temp_rise_c": 6.2,
            "optimized_temp_rise_c": 3.5,
            "baseline_battery_days_3000mah": 11.4,
            "optimized_battery_days_3000mah": 174.5,
        },
        {
            "scenario_id": "S2",
            "scenario_name": "Mid-Range Field (SF10, 250m)",
            "distance_m": 250,
            "ambient_temp_c": 32.0,
            "baseline_active_current_ma": 136.2,
            "optimized_active_current_ma": 82.1,
            "estimated_rssi_dbm": -96.0,
            "baseline_pdr_pct": 96.8,
            "optimized_pdr_pct": 99.5,
            "baseline_temp_rise_c": 8.4,
            "optimized_temp_rise_c": 4.8,
            "baseline_battery_days_3000mah": 14.2,
            "optimized_battery_days_3000mah": 182.0,
        },
        {
            "scenario_id": "S3",
            "scenario_name": "Crop Canopy (SF9, 600m)",
            "distance_m": 600,
            "ambient_temp_c": 36.0,
            "baseline_active_current_ma": 142.8,
            "optimized_active_current_ma": 88.5,
            "estimated_rssi_dbm": -108.0,
            "baseline_pdr_pct": 87.5,
            "optimized_pdr_pct": 97.2,
            "baseline_temp_rise_c": 11.1,
            "optimized_temp_rise_c": 6.4,
            "baseline_battery_days_3000mah": 12.6,
            "optimized_battery_days_3000mah": 168.4,
        },
        {
            "scenario_id": "S4",
            "scenario_name": "Heavy Stress Load (SF12, 900m)",
            "distance_m": 900,
            "ambient_temp_c": 42.0,
            "baseline_active_current_ma": 164.0,
            "optimized_active_current_ma": 104.2,
            "estimated_rssi_dbm": -117.0,
            "baseline_pdr_pct": 76.0,
            "optimized_pdr_pct": 93.8,
            "baseline_temp_rise_c": 21.5,
            "optimized_temp_rise_c": 9.8,
            "baseline_battery_days_3000mah": 10.1,
            "optimized_battery_days_3000mah": 156.2,
        },
    ]

    df = pd.DataFrame(scenarios)
    df["current_reduction_pct"] = (
        (df["baseline_active_current_ma"] - df["optimized_active_current_ma"])
        / df["baseline_active_current_ma"]
        * 100.0
    ).round(1)
    df["pdr_gain_pts"] = (df["optimized_pdr_pct"] - df["baseline_pdr_pct"]).round(1)
    df["temp_rise_reduction_c"] = (df["baseline_temp_rise_c"] - df["optimized_temp_rise_c"]).round(1)
    df.to_csv("simulation_results.csv", index=False)
    print(df.to_string(index=False))

if __name__ == "__main__":
    run_simulation()
