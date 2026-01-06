#!/usr/bin/env python3
"""
Searchable Encryption PoC - E-Health Dataset Generator
=======================================================
Generates synthetic medical records for benchmarking SSE schemes.

This script creates a dataset of patient records with medical keywords
that can be used consistently across all SSE implementations.

Usage:
    python generate_dataset.py [--num-docs 1000] [--output-dir ./data]
"""

import os
import json
import random
import hashlib
import argparse
from datetime import datetime, timedelta
from typing import List, Dict, Any

# Medical vocabulary for realistic e-health data
DIAGNOSES = [
    "diabetes", "hypertension", "asthma", "arthritis", "depression",
    "anxiety", "migraine", "obesity", "anemia", "bronchitis",
    "pneumonia", "influenza", "COVID", "cancer", "leukemia",
    "alzheimer", "parkinson", "epilepsy", "hepatitis", "cirrhosis",
    "gastritis", "colitis", "nephritis", "dermatitis", "psoriasis"
]

TREATMENTS = [
    "insulin", "metformin", "lisinopril", "amlodipine", "salbutamol",
    "ibuprofen", "acetaminophen", "omeprazole", "sertraline", "fluoxetine",
    "prednisone", "amoxicillin", "azithromycin", "chemotherapy", "radiation",
    "physiotherapy", "surgery", "dialysis", "transplant", "immunotherapy"
]

DEPARTMENTS = [
    "cardiology", "neurology", "oncology", "pediatrics", "orthopedics",
    "dermatology", "psychiatry", "radiology", "emergency", "surgery"
]

FIRST_NAMES = [
    "James", "Mary", "John", "Patricia", "Robert", "Jennifer", "Michael",
    "Linda", "William", "Elizabeth", "David", "Barbara", "Richard", "Susan",
    "Joseph", "Jessica", "Thomas", "Sarah", "Charles", "Karen", "Marco",
    "Giulia", "Francesco", "Francesca", "Alessandro", "Chiara", "Lorenzo"
]

LAST_NAMES = [
    "Smith", "Johnson", "Williams", "Brown", "Jones", "Garcia", "Miller",
    "Davis", "Rodriguez", "Martinez", "Rossi", "Russo", "Ferrari", "Esposito",
    "Bianchi", "Romano", "Colombo", "Ricci", "Marino", "Greco"
]


def generate_patient_id() -> str:
    """Generate a unique patient ID."""
    return f"PAT-{random.randint(100000, 999999)}"


def generate_date(start_year: int = 2020, end_year: int = 2024) -> str:
    """Generate a random date string."""
    start = datetime(start_year, 1, 1)
    end = datetime(end_year, 12, 31)
    delta = end - start
    random_days = random.randint(0, delta.days)
    date = start + timedelta(days=random_days)
    return date.strftime("%Y-%m-%d")


def generate_medical_record(doc_id: int) -> Dict[str, Any]:
    """Generate a single medical record with searchable keywords."""
    
    # Assign 1-3 diagnoses per patient
    num_diagnoses = random.randint(1, 3)
    diagnoses = random.sample(DIAGNOSES, num_diagnoses)
    
    # Assign 1-4 treatments
    num_treatments = random.randint(1, 4)
    treatments = random.sample(TREATMENTS, num_treatments)
    
    # Generate patient info
    patient_id = generate_patient_id()
    first_name = random.choice(FIRST_NAMES)
    last_name = random.choice(LAST_NAMES)
    age = random.randint(18, 90)
    department = random.choice(DEPARTMENTS)
    
    # Create clinical notes with keywords embedded
    notes = f"Patient {first_name} {last_name} presented with symptoms consistent with {diagnoses[0]}. "
    if len(diagnoses) > 1:
        notes += f"Additionally diagnosed with {', '.join(diagnoses[1:])}. "
    notes += f"Prescribed treatment includes {', '.join(treatments)}. "
    notes += f"Follow-up scheduled in {random.choice(['2 weeks', '1 month', '3 months'])}."
    
    record = {
        "doc_id": doc_id,
        "patient_id": patient_id,
        "first_name": first_name,
        "last_name": last_name,
        "age": age,
        "department": department,
        "diagnoses": diagnoses,
        "treatments": treatments,
        "admission_date": generate_date(),
        "clinical_notes": notes,
        # Keywords for SSE indexing (combined from all searchable fields)
        "keywords": list(set(diagnoses + treatments + [department, first_name.lower(), last_name.lower()]))
    }
    
    return record


def generate_dataset(num_docs: int, output_dir: str) -> Dict[str, Any]:
    """Generate complete dataset and save to files."""
    
    os.makedirs(output_dir, exist_ok=True)
    os.makedirs(os.path.join(output_dir, "documents"), exist_ok=True)
    
    records = []
    keyword_index = {}  # keyword -> list of doc_ids (for verification)
    
    print(f"Generating {num_docs} medical records...")
    
    for i in range(num_docs):
        record = generate_medical_record(i)
        records.append(record)
        
        # Build plaintext index for verification
        for keyword in record["keywords"]:
            if keyword not in keyword_index:
                keyword_index[keyword] = []
            keyword_index[keyword].append(i)
        
        # Save individual document as text file (for Clusion/OpenSSE)
        doc_content = f"""Document ID: {record['doc_id']}
Patient ID: {record['patient_id']}
Name: {record['first_name']} {record['last_name']}
Age: {record['age']}
Department: {record['department']}
Diagnoses: {', '.join(record['diagnoses'])}
Treatments: {', '.join(record['treatments'])}
Admission Date: {record['admission_date']}

Clinical Notes:
{record['clinical_notes']}

Keywords: {', '.join(record['keywords'])}
"""
        with open(os.path.join(output_dir, "documents", f"doc_{i:05d}.txt"), "w") as f:
            f.write(doc_content)
    
    # Save complete dataset as JSON (for MongoDB, CipherSweet, Findex)
    with open(os.path.join(output_dir, "dataset.json"), "w") as f:
        json.dump(records, f, indent=2)
    
    # Save keyword index for verification
    with open(os.path.join(output_dir, "keyword_index.json"), "w") as f:
        json.dump(keyword_index, f, indent=2)
    
    # Generate statistics
    stats = {
        "total_documents": num_docs,
        "total_keywords": len(keyword_index),
        "keyword_distribution": {k: len(v) for k, v in keyword_index.items()},
        "avg_keywords_per_doc": sum(len(r["keywords"]) for r in records) / num_docs,
        "diagnoses_used": DIAGNOSES,
        "treatments_used": TREATMENTS
    }
    
    with open(os.path.join(output_dir, "statistics.json"), "w") as f:
        json.dump(stats, f, indent=2)
    
    print(f"Dataset generated successfully!")
    print(f"  - {num_docs} documents saved to {output_dir}/documents/")
    print(f"  - JSON dataset: {output_dir}/dataset.json")
    print(f"  - Keyword index: {output_dir}/keyword_index.json")
    print(f"  - Statistics: {output_dir}/statistics.json")
    print(f"\nKeyword distribution (top 10):")
    
    sorted_keywords = sorted(keyword_index.items(), key=lambda x: len(x[1]), reverse=True)[:10]
    for keyword, docs in sorted_keywords:
        print(f"  {keyword}: {len(docs)} documents")
    
    return stats


def generate_test_queries(output_dir: str) -> List[Dict[str, Any]]:
    """Generate a set of test queries for benchmarking."""
    
    queries = [
        # Single keyword queries (common)
        {"type": "single", "keywords": ["diabetes"], "description": "Common diagnosis"},
        {"type": "single", "keywords": ["COVID"], "description": "Specific diagnosis"},
        {"type": "single", "keywords": ["cardiology"], "description": "Department search"},
        {"type": "single", "keywords": ["insulin"], "description": "Treatment search"},
        {"type": "single", "keywords": ["nonexistent"], "description": "Non-matching keyword"},
        
        # Boolean queries (for Clusion)
        {"type": "AND", "keywords": ["diabetes", "insulin"], "description": "Diagnosis AND treatment"},
        {"type": "OR", "keywords": ["diabetes", "hypertension"], "description": "Multiple diagnoses"},
        {"type": "AND", "keywords": ["cancer", "chemotherapy"], "description": "Cancer treatment"},
        
        # Range queries (for MongoDB QE v7.0)
        {"type": "range", "field": "age", "min": 30, "max": 50, "description": "Age range 30-50"},
        {"type": "range", "field": "age", "min": 65, "max": 100, "description": "Elderly patients"},
    ]
    
    with open(os.path.join(output_dir, "test_queries.json"), "w") as f:
        json.dump(queries, f, indent=2)
    
    print(f"\nTest queries saved to {output_dir}/test_queries.json")
    return queries


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description="Generate synthetic e-health dataset for SSE benchmarking")
    parser.add_argument("--num-docs", type=int, default=1000, help="Number of documents to generate")
    parser.add_argument("--output-dir", type=str, default="./data", help="Output directory")
    parser.add_argument("--seed", type=int, default=42, help="Random seed for reproducibility")
    
    args = parser.parse_args()
    
    random.seed(args.seed)
    
    stats = generate_dataset(args.num_docs, args.output_dir)
    queries = generate_test_queries(args.output_dir)
    
    print("\n" + "="*60)
    print("Dataset generation complete! Ready for SSE benchmarking.")
    print("="*60)
