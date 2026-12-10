/* Deterministic queue transition gates; absent from normal builds. */
#ifdef XSB_QUEUE_AUDIT
static pthread_mutex_t queue_audit_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t queue_audit_condition = PTHREAD_COND_INITIALIZER;
static int queue_audit_id, queue_audit_phase, queue_audit_reached;
static int queue_audit_released = 1;

static void queue_audit_pause(XSB_MQ_Ptr q, int phase) {
  pthread_mutex_lock(&queue_audit_mutex);
  if (queue_audit_phase == phase && queue_audit_id == q->id) {
    queue_audit_phase = 0;
    queue_audit_reached = 1;
    pthread_cond_broadcast(&queue_audit_condition);
    while (!queue_audit_released)
      pthread_cond_wait(&queue_audit_condition,&queue_audit_mutex);
  }
  pthread_mutex_unlock(&queue_audit_mutex);
}

/* Observe registration while queue_wait_mutex is held. The requester cannot
 * publish an interrupt until pthread_cond_wait atomically releases that mutex. */
static void queue_audit_observe(XSB_MQ_Ptr q, int phase) {
  pthread_mutex_lock(&queue_audit_mutex);
  if (queue_audit_phase == phase && queue_audit_id == q->id) {
    queue_audit_phase = 0;
    queue_audit_reached = 1;
    pthread_cond_broadcast(&queue_audit_condition);
  }
  pthread_mutex_unlock(&queue_audit_mutex);
}

static void queue_audit_resources(CTXTdecl) {
  XSB_MQ_Ptr q;
  int active = 0, cells = 0, free_entries = 0;
  pthread_mutex_lock(&pub_mq_mutex);
  for (q = mq_first_queue; q; q = q->next_entry) {
    pthread_mutex_lock(&q->mq_mutex);
    if (!q->deleted) { active++; cells += q->size; }
    pthread_mutex_unlock(&q->mq_mutex);
  }
  for (q = mq_first_free; q; q = q->next_entry) free_entries++;
  pthread_mutex_unlock(&pub_mq_mutex);
  ctop_int(CTXTc 5,active);
  ctop_int(CTXTc 6,cells);
  ctop_int(CTXTc 7,free_entries);
}

/* 0 releases/disarms even after partial setup; 1 arms; 2 awaits arrival. */
static xsbBool queue_audit_request(CTXTdecl) {
  int action = ptoc_int(CTXTc 2);
  if (action == 4) { queue_audit_resources(CTXT); return TRUE; }
  if (action == 3) {
    queue_audit_pause(&mq_table[THREAD_ENTRY(ptoc_int(CTXTc 3))],ptoc_int(CTXTc 4));
    return TRUE;
  }
  pthread_mutex_lock(&queue_audit_mutex);
  if (action == 1) {
    queue_audit_id = ptoc_int(CTXTc 3);
    queue_audit_phase = ptoc_int(CTXTc 4);
    queue_audit_reached = 0;
    queue_audit_released = 0;
  } else if (action == 2) {
    while (!queue_audit_reached)
      pthread_cond_wait(&queue_audit_condition,&queue_audit_mutex);
  } else {
    queue_audit_phase = 0;
    queue_audit_released = 1;
    pthread_cond_broadcast(&queue_audit_condition);
  }
  pthread_mutex_unlock(&queue_audit_mutex);
  return TRUE;
}
#else
#define queue_audit_pause(q, phase) ((void)0)
#define queue_audit_observe(q, phase) ((void)0)
#endif
