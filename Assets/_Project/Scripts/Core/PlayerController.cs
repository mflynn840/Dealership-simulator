using UnityEngine;
using PineRidge.Core;

namespace PineRidge.Core
{
    public class PlayerController : MonoBehaviour
    {
        [SerializeField] private float moveSpeed = 5f;
        [SerializeField] private float rotationSpeed = 120f;
        [SerializeField] private Camera playerCamera;

        private Rigidbody rb;
        private Vector3 moveInput;
        private float lookX;

        private void Awake()
        {
            rb = GetComponent<Rigidbody>();
            if (playerCamera == null) playerCamera = Camera.main;
        }

        private void Update()
        {
            float h = Input.GetAxisRaw("Horizontal");
            float v = Input.GetAxisRaw("Vertical");
            moveInput = new Vector3(h, 0, v).normalized * moveSpeed;

            float mouseX = Input.GetAxis("Mouse X") * rotationSpeed * Time.deltaTime;
            lookX += mouseX;
            transform.rotation = Quaternion.Euler(0, lookX, 0);
        }

        private void FixedUpdate()
        {
            if (rb != null)
            {
                rb.linearVelocity = new Vector3(moveInput.x, rb.linearVelocity.y, moveInput.z);
            }
        }
    }
}