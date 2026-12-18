/*
 * ============================================
 * file: main.c
 * @Author Nikos Metaxakis (csdp1437@csd.uoc.gr)
 * @Version 23/11/2026
 *
 * @e-mail hy240@csd.uoc.gr
 *
 * @brief Main function
 *        for CS240 Project Phase 2,
 *        Winter Semester 2026-2027
 * ============================================
 */

#include <ctype.h>
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Enable in Makefile
#ifdef DEBUG_PRINTS_ENABLED
#define DebugPrint(...) fprintf(stderr, __VA_ARGS__);
#else
#define DebugPrint(...)
#endif

#define GALAXIES_CAP_N 1024

typedef struct galaxy galaxy_t;
typedef struct solar solar_t;
typedef struct planet planet_t;

struct galaxy {
  int gid;
  solar_t *solars;
  solar_t *ssentinel;
  planet_t *orphans;
};

struct solar {
  int sid;
  planet_t *planets;
  planet_t *psentinel;
  solar_t *next;
};

struct planet {
  int pid;
  int distance;
  planet_t *lc;
  planet_t *rc;
  planet_t *parent;
};

galaxy_t Galaxies[GALAXIES_CAP_N];

// Globals for Bonus 2 (Universal Hashing)
int max_id_g = 0;
int primes_g[160] = {
    5,   7,   11,  13,  17,  19,  23,  29,  31,  37,  41,  43,  47,  53,  59,
    61,  67,  71,  73,  79,  83,  89,  97,  101, 103, 107, 109, 113, 127, 131,
    137, 139, 149, 151, 157, 163, 167, 173, 179, 181, 191, 193, 197, 199, 211,
    223, 227, 229, 233, 239, 241, 251, 257, 263, 269, 271, 277, 281, 283, 293,
    307, 311, 313, 317, 331, 337, 347, 349, 353, 359, 367, 373, 379, 383, 389,
    397, 401, 409, 419, 421, 431, 433, 439, 443, 449, 457, 461, 463, 467, 479,
    487, 491, 499, 503, 509, 521, 523, 541, 547, 557, 563, 569, 571, 577, 587,
    593, 599, 601, 607, 613, 617, 619, 631, 641, 643, 647, 653, 659, 661, 673,
    677, 683, 691, 701, 709, 719, 727, 733, 739, 743, 751, 757, 761, 769, 773,
    787, 797, 809, 811, 821, 823, 827, 829, 839, 853, 857, 859, 863, 877, 881,
    883, 887, 907, 911, 919, 929, 937, 941, 947, 953};

// Helper functions go here
static int galaxyPtr;
void SL_Remove(galaxy_t *galaxy, int sid) {
  if (galaxy == NULL || galaxy->ssentinel == NULL ||
      galaxy->solars == galaxy->ssentinel)
    return;
  solar_t *toBeRemoved = galaxy->solars;
  solar_t *prevOfDeleted = NULL;

  while (toBeRemoved != galaxy->ssentinel && toBeRemoved->sid != sid) {
    prevOfDeleted = toBeRemoved;
    toBeRemoved = toBeRemoved->next;
  }
  // ama de to vrei
  if (toBeRemoved == galaxy->ssentinel)
    return;

  // an pao na vgalo to ena poy uparxei
  if (toBeRemoved == galaxy->solars) {
    galaxy->solars = toBeRemoved->next;

    toBeRemoved->sid = -1;

  } else {
    // an otidhpote allo
    prevOfDeleted->next = toBeRemoved->next;
    toBeRemoved->next = NULL;
  }

  if (galaxy->ssentinel->next == toBeRemoved) {
    galaxy->ssentinel->next = prevOfDeleted;
  }
  if (toBeRemoved ->psentinel != NULL) {
    // free(toBeRemoved  ->psentinel);
    toBeRemoved ->psentinel = NULL;
  }
  free(toBeRemoved);
}
solar_t *SL_Search(galaxy_t *galaxy, int sid) {
  if (galaxy == NULL || galaxy->ssentinel == NULL || galaxy->solars == NULL)
    return NULL;
  solar_t *toBeFound = galaxy->solars;
  while (toBeFound != NULL && toBeFound != galaxy->ssentinel &&
         toBeFound->sid != sid) {
    toBeFound = toBeFound->next;
  }
  if (toBeFound != NULL && toBeFound == galaxy->ssentinel)
    return NULL;
  return toBeFound;
}
void SL_Insert(galaxy_t *galaxy, int sid) {
  if (galaxy == NULL || galaxy->ssentinel == NULL)
    return;
  solar_t *newStar = (solar_t *)malloc(sizeof(solar_t));
  newStar->sid = sid;

  planet_t *psent = (planet_t *)malloc(sizeof(planet_t));
  psent->distance = -1;
  psent->lc = NULL;
  psent->rc = NULL;
  psent->parent = NULL;
  psent->pid = -1;

  newStar->planets = psent;
  newStar->psentinel = psent;

  if (galaxy->ssentinel->next == NULL) {
    newStar->next = galaxy->ssentinel;
    galaxy->solars = newStar;
    galaxy->ssentinel->next = newStar;
  } else {
    newStar->next = galaxy->ssentinel;
    galaxy->ssentinel->next->next = newStar;

    galaxy->ssentinel->next = newStar;
  }
}
planet_t *PlanetInsert(solar_t *head, planet_t *toAdd) {
  if (toAdd == NULL || head == NULL)
    return NULL;

  planet_t *planetsHead = head->planets;
  planet_t *psent = head->psentinel;

  if (planetsHead == psent) {
    // tree was empty
    toAdd->lc = psent;
    toAdd->rc = psent;
    toAdd->parent = psent;
    return toAdd;
  }

  // try to move ptr to correct place
  planet_t *par = NULL;
  while (planetsHead != psent) {
    if (planetsHead->distance > toAdd->distance) {
      par = planetsHead;
      planetsHead = planetsHead->lc;
    } else {
      par = planetsHead;
      planetsHead = planetsHead->rc;
    }
  }
  // makes sure the planetHead follows the correct path for the toadd , reached
  // the end and keeps the parent.
  //  the parent will have the toadd as child
  if (par->distance > toAdd->distance)
    par->lc = toAdd;
  else
    par->rc = toAdd;

  toAdd->parent = par;
  toAdd->lc = toAdd->rc = psent;

  return head->planets;
};
void PlanetPrint(planet_t *head) {
  if (head == NULL || head->pid == -1)return;
  PlanetPrint(head->lc);
  printf("%d : %d\n", head->pid, head->distance); // visit?
  PlanetPrint(head->rc);
};
planet_t *PlanetFind(planet_t *head, planet_t *psent, int pid) {
  if (head == psent || head == NULL)
    return NULL;
  if (head->pid == pid)
    return head;
  planet_t *isLeft = PlanetFind(head->lc, psent, pid);
  if (isLeft != NULL)
    return isLeft;
  return PlanetFind(head->rc, psent, pid);
};
planet_t *PlanetRemove(solar_t *head, planet_t *toBeRemoved) {
  if (head == NULL || toBeRemoved == NULL || toBeRemoved == head->psentinel)
    return head->planets;
  planet_t *planetHead = head->planets;
  planet_t *psent = head->psentinel;

  planet_t *succ = toBeRemoved;
  if (toBeRemoved->lc != psent && toBeRemoved->rc != psent) {
    succ = toBeRemoved->rc;
    while (succ->lc != psent)
      succ = succ->lc;
    toBeRemoved->pid = succ->pid;
    toBeRemoved->distance = succ->distance;
  }

  planet_t *child = (succ->lc != psent) ? succ->lc : succ->rc;

  if (child != psent) {
    child->parent = succ->parent;
  }

  if (succ->parent == psent) {
    head->planets = child;
  } else if (succ == succ->parent->lc) {
    succ->parent->lc = child;
  } else {
    succ->parent->rc = child;
  }
  if (succ != psent)free(succ);
  return head->planets;
};

void SplitBst(planet_t *head, int dist, planet_t **belowDistTree,
              planet_t **aboveDistTree) {
  if (head == NULL || head->pid == -1) {
    *belowDistTree = NULL;
    *aboveDistTree = NULL;
    return;
  };

  if (head->distance > dist) {
    *aboveDistTree = head;
    SplitBst(head->lc, dist, belowDistTree, &(*aboveDistTree)->lc);
  } else {
    *belowDistTree = head;
    SplitBst(head->rc, dist, &(*belowDistTree)->rc, aboveDistTree);
  }
}

struct Qnode {
  planet_t *data;
  struct Qnode *next;
};
typedef struct Qnode Qnode;
typedef struct {
  Qnode *front;
  Qnode *back;
} Queue;
Queue *makeEmptyQueue() {
  Queue *new = (Queue *)malloc(sizeof(Queue));
  new->front = new->back = NULL;
  return new;
}
int isEmptyQ(Queue *queue) { return queue->front == NULL; }
void Enqueue(Queue *queue, planet_t *toQ) {
  Qnode *toAddQ = (Qnode *)malloc(sizeof(Qnode));
  toAddQ->data = toQ;
  toAddQ->next = NULL;
  if (isEmptyQ(queue)) {
    queue->front = queue->back = toAddQ;
  } else {
    queue->back->next = toAddQ;
    queue->back = toAddQ;
  }
}
planet_t *Deqeueu(Queue *queue) {
  if (isEmptyQ(queue))
    return NULL;
  Qnode *toBeFree = queue->front;
  planet_t *temp = toBeFree->data;
  queue->front = queue->front->next;
  if (queue->front == NULL) {
    queue->back = NULL;
  }
  free(toBeFree);
  return temp;
}

planet_t *OrphanInsert(planet_t *head, planet_t *toBeAdded) {
  if (head == NULL)
    return toBeAdded;

  Queue *q = makeEmptyQueue();
  Enqueue(q, head);
  while (!isEmptyQ(q)) {
    planet_t *curr = Deqeueu(q);
    if (curr->lc == NULL) {
      curr->lc = toBeAdded;
      break;
    } else {
      Enqueue(q, curr->lc);
    }
    if (curr->rc == NULL) {
      curr->rc = toBeAdded;
      break;
    } else {
      Enqueue(q, curr->rc);
    }
  }
  // frees
  while (!isEmptyQ(q))
    Deqeueu(q);
  free(q);
  return head;
};
void OrphanPrint(planet_t *head, int forEventI) {
  if (head == NULL)
    return;
  OrphanPrint(head->lc, forEventI);
  if (forEventI == 1)
    printf(" %d, ", head->pid);
  else
    printf(" %d : %d\n", head->pid, head->distance);
  OrphanPrint(head->rc, forEventI);
};
planet_t *OrphanFind(planet_t *head, int oid) {
  if (head == NULL)
    return NULL;
  if (oid == head->pid)
    return head;
  planet_t *lc = OrphanFind(head->lc, oid);
  if (lc != NULL)
    return lc;
  return OrphanFind(head->rc, oid);
};
planet_t *OrphanRemove(planet_t *head, planet_t *toBeRemoved) {
  // ετσω πως το find δεν εχει βγαλει NULL;
  planet_t *lastPlanet = NULL;
  planet_t *lastPlanetPar = NULL;
  Queue *q = makeEmptyQueue();
  Enqueue(q, head);

  while (!isEmptyQ(q)) {
    planet_t *curr = Deqeueu(q);
    lastPlanet = curr;

    if (curr->lc != NULL) {
      lastPlanetPar = curr;
      Enqueue(q, curr->lc);
    }
    if (curr->rc != NULL) {
      lastPlanetPar = curr;
      Enqueue(q, curr->rc);
    }
  }
  free(q);

  if (head == lastPlanet) {
    free(head);
    return NULL;
  }

  toBeRemoved->pid = lastPlanet->pid;

  if (lastPlanetPar->lc == lastPlanet) {
    lastPlanetPar->lc = NULL;
  } else {
    lastPlanetPar->rc = NULL;
  }
  lastPlanet->pid = -1;
  lastPlanet->parent = NULL;
  free(lastPlanet);

  return head;
};

planet_t *freeTree(planet_t *head, planet_t *aboveDistTree, int dist) {
  if (head == NULL || head->pid == -1)
    return aboveDistTree;
  aboveDistTree = freeTree(head->lc, aboveDistTree, dist);
  aboveDistTree = freeTree(head->rc, aboveDistTree, dist);

  if (head->distance > dist) {
    head->distance = 0;
    head->lc = head->rc = head->parent = NULL;
    aboveDistTree = OrphanInsert(aboveDistTree, head);
  } else {
    free(head);
  }
  return aboveDistTree;
};
void freeTreeForEventE(planet_t *head) {
  if (head == NULL || head->pid == -1)
    return;
  freeTreeForEventE(head->lc);
  freeTreeForEventE(head->rc);

  // metadiatetagmeni gia na mh zvisies ton parent kai dialithi
  head->distance = head->pid = -1;
  head->lc = head->rc = head->parent = NULL;
  free(head);
}

void EventBigBang(void);
void EventGalaxyCreation(int gid);
void EventStarBirth(int sid, int gid);
void EventPlanetCreation(int pid, int distance, int sid);
void EventStarDeath(int sid, int distance);
void EventPlanetOrphanCrash(int oid, int pid);
void EventLookupPlanet(int pid);
void EventLookupOrphanPlanet(int oid);
void EventPrintSolar(int sid);
void EventPrintOrphans(int gid);
void EventPrintGalaxy(int gid);
void EventPrintUniverse(void);
void EventEndOfWorld(void);
void EventBinaryStarCreation(int sid1, int distance, int sid2, int sid3);

void EventBigBang(void) {
  DebugPrint("B\n");
  // TODO: Student Implementation
  for (int i = 0; i < GALAXIES_CAP_N; i++) {
    Galaxies[i].gid = INT_MAX;
    Galaxies[i].solars = NULL;
    Galaxies[i].ssentinel = NULL;
    Galaxies[i].orphans = NULL;
  }

  galaxyPtr = 0;
  printf("Β DONE\n");
}
void EventGalaxyCreation(int gid) {
  DebugPrint("G %d\n", gid);
  // TODO: Student Implementation
  if (galaxyPtr >= GALAXIES_CAP_N)
    return;
  Galaxies[galaxyPtr].gid = gid;
  solar_t *sentinel = (solar_t *)malloc(sizeof(solar_t));
  sentinel->planets = NULL;
  sentinel->sid = -1;
  sentinel->next = NULL;
  Galaxies[galaxyPtr].ssentinel = sentinel;
  Galaxies[galaxyPtr].solars = sentinel;
  Galaxies[galaxyPtr].orphans = NULL;
  galaxyPtr++;

  printf("G %d\n", gid);
  printf("Galaxies = ");
  int i = 0;
  for (; i < galaxyPtr - 1; i++)
    printf("%d,", Galaxies[i].gid);
  printf("%d", Galaxies[i].gid);
  printf("\nDONE\n");
}
void EventStarBirth(int sid, int gid) {
  DebugPrint("S %d %d\n", sid, gid);
  // TODO: Student Implementation
  int p = 0;
  while (p < galaxyPtr && Galaxies[p].gid != gid)
    p++;
  if (p == galaxyPtr)
    return;

  // to move p to the right spot In Galaxies Table;
  SL_Insert(&Galaxies[p], sid);

  printf("S %d %d \n Solars = ", sid, gid);
  for (solar_t *i = Galaxies[p].solars; i->sid != -1; i = i->next) {
    printf("%d", i->sid);
    if (i->next->sid != -1) {
      printf(",");
    } else {
      printf("\n");
    }
  }
  printf("DONE\n");
}
void EventPlanetCreation(int pid, int distance, int sid) {
  DebugPrint("P %d %d %d\n", pid, distance, sid);
  // TODO: Student Implementation
  solar_t *solarForNewPlanet = NULL;
  for (int i = 0; i < galaxyPtr; i++) {
    solarForNewPlanet = SL_Search(&Galaxies[i], sid);
    if (solarForNewPlanet != NULL)
      break;
  }
  // ama de to vrei
  if (solarForNewPlanet == NULL)
    return;

  planet_t *toBeAdded = (planet_t *)malloc(sizeof(planet_t));
  toBeAdded->pid = pid;
  toBeAdded->distance = distance;
  toBeAdded->lc = toBeAdded->rc = toBeAdded->parent = NULL;
  solarForNewPlanet->planets = PlanetInsert(solarForNewPlanet, toBeAdded);

  printf("P %d %d %d\n", pid, distance, sid);

  PlanetPrint(solarForNewPlanet->planets);

  printf("DONE\n");
}
void EventStarDeath(int sid, int distance) {
  DebugPrint("D %d %d\n", sid, distance);
  // TODO: Student Implementation
  solar_t *solarToBeGone = NULL;
  int i = 0;
  for (; i < galaxyPtr; i++) {
    solarToBeGone = SL_Search(&Galaxies[i], sid);
    if (solarToBeGone != NULL)
      break;
  }
  // ama de to vrei
  if (solarToBeGone == NULL)
    return;

  Galaxies[i].orphans = freeTree(solarToBeGone->planets, Galaxies[i].orphans, distance);

  free(solarToBeGone->psentinel);
  SL_Remove(&Galaxies[i], sid);

  printf("D %d %d\n", sid, distance);
  printf("Solars =");
  for (solar_t *p = Galaxies[i].solars; p != Galaxies[i].ssentinel;
       p = p->next) {
    if (p->next != Galaxies[i].ssentinel)
      printf(" %d, ", p->sid);
    else
      printf(" %d\n", p->sid);
  }
  printf("Orphans =\n");
  OrphanPrint(Galaxies[i].orphans, 0);
  printf("\nDONE\n");
}
void EventPlanetOrphanCrash(int oid, int pid) {
  DebugPrint("O %d %d\n", oid, pid);
  // TODO: Student Implementation
  if (oid == -1 || pid == -1)
    return;
  int i = 0, k = 0;
  solar_t *fromSol = NULL;
  planet_t *toBeCrashedFromPl = NULL;
  for (; i < galaxyPtr; i++) {
    for (fromSol = Galaxies[i].solars;
         fromSol != NULL && fromSol != Galaxies[i].ssentinel;
         fromSol = fromSol->next) {
      toBeCrashedFromPl = PlanetFind(fromSol->planets, fromSol->psentinel, pid);
      if (toBeCrashedFromPl != NULL)
        break;
    }
    if (toBeCrashedFromPl != NULL)
      break;
  }
  if (toBeCrashedFromPl == NULL)
    return;

  planet_t *toBeCrachedFromOrph = NULL;
  for (; k < galaxyPtr; k++) {
    toBeCrachedFromOrph = OrphanFind(Galaxies[k].orphans, oid);
    if (toBeCrachedFromOrph != NULL)
      break;
  }
  if (toBeCrachedFromOrph == NULL)
    return;

  fromSol->planets = PlanetRemove(fromSol, toBeCrashedFromPl);
  Galaxies[k].orphans = OrphanRemove(Galaxies[k].orphans, toBeCrachedFromOrph);

  printf("O %d %d\n", oid, pid);
  printf("Planets = \n");
  PlanetPrint(fromSol->planets);
  printf("Orphans = ");
  OrphanPrint(Galaxies[k].orphans, 0);
  printf("\nDONE\n");
}
void EventLookupPlanet(int pid) {
  DebugPrint("L %d\n", pid);
  // TODO: Student Implementation
  int gid = 0, sid = 0;

  planet_t *plantToFind = NULL;
  for (int i = 0; i < galaxyPtr; i++) {
    solar_t *solarSearched = Galaxies[i].solars;
    solar_t *currSolSent = Galaxies[i].ssentinel;
    while (solarSearched != currSolSent && plantToFind == NULL) {
      plantToFind =
          PlanetFind(solarSearched->planets, solarSearched->psentinel, pid);
      if (plantToFind != NULL) {
        gid = Galaxies[i].gid;
        sid = solarSearched->sid;
      }
      solarSearched = solarSearched->next;
    }
  }

  if (plantToFind == NULL)
    return;

  printf("L %d\n", pid);
  printf("%d : %d : %d\n", gid, sid, plantToFind->distance);
  printf("DONE\n");
}
void EventLookupOrphanPlanet(int oid) {
  DebugPrint("K %d\n", oid);
  // TODO: Student Implementation
  int i = 0;
  planet_t *tobeFound = NULL;
  for (; i < galaxyPtr; i++) {
    tobeFound = OrphanFind(Galaxies[i].orphans, oid);
    if (tobeFound != NULL)
      break;
  }

  if (tobeFound == NULL)
    return;

  printf("K %d\n %d\n DONE\n", oid, Galaxies[i].gid);
}
void EventPrintSolar(int sid) {
  DebugPrint("H %d\n", sid);
  // TODO: Student Implementation
  solar_t *solarPrinted = NULL;
  for (int i = 0; i < galaxyPtr; i++) {
    solarPrinted = SL_Search(&Galaxies[i], sid);
    if (solarPrinted != NULL)
      break;
  }
  // ama de to vrei
  if (solarPrinted == NULL)
    return;
  printf("H %d\n", sid);
  printf("Planets = \n");
  PlanetPrint(solarPrinted->planets);
  printf("DONE\n");
}
void EventPrintOrphans(int gid) {
  DebugPrint("I %d\n", gid);
  // TODO: Student Implementation
  int i = 0;
  for (; i < galaxyPtr; i++) {
    if (Galaxies[i].gid == gid)
      break;
  }
  if (i == galaxyPtr)
    return;

  printf("I %d\n", gid);
  printf("Orphans = \n");
  OrphanPrint(Galaxies[i].orphans, 1);
  printf("\nDONE\n");
}
void EventPrintGalaxy(int gid) {
  DebugPrint("J %d\n", gid);
  // TODO: Student Implementation
  int i = 0;
  for (; i < galaxyPtr; i++) {
    if (Galaxies[i].gid == gid)
      break;
  }
  if (i == galaxyPtr)
    return;

  printf("J %d\n", Galaxies[i].gid);
  printf("Solars = \n");
  for (solar_t *ptr = Galaxies[i].solars;
       ptr != NULL && ptr != Galaxies[i].ssentinel; ptr = ptr->next)
    EventPrintSolar(ptr->sid);
  printf("Orphan plamets = \n");
  EventPrintOrphans(Galaxies[i].gid);
  printf("\nDONE\n");
}
void EventPrintUniverse(void) {
  DebugPrint("U\n");
  // TODO: Student Implementation
  printf("U\n");
  for (int i = 0; i < galaxyPtr; i++)
    EventPrintGalaxy(Galaxies[i].gid);
  printf("\nDone\n");
}
void EventEndOfWorld(void) {
  DebugPrint("E\n");
  // TODO: Student Implementation
  for (int i = 0; i < galaxyPtr; i++) {
    solar_t *ptr = Galaxies[i].solars;
    while (ptr != NULL && ptr != Galaxies[i].ssentinel) {
      solar_t *nextSolar = ptr->next;

      freeTreeForEventE(ptr->planets);
      free(ptr->psentinel);
      free(ptr);

      ptr = nextSolar;
    }
    free(ptr);
    Galaxies[i].ssentinel = NULL;
    Galaxies[i].solars = NULL;

    freeTreeForEventE(Galaxies[i].orphans);
    Galaxies[i].orphans = NULL;
    Galaxies[i].gid = INT_MAX;
  }
  galaxyPtr = 0;
  printf("\nE DONE\n");
}

void EventBinaryStarCreation(int sid1, int distance, int sid2, int sid3) {
  DebugPrint("C %d %d %d %d\n", sid1, distance, sid2, sid3);
  // TODO: Student Implementation (Bonus 1)
  int i = 0;
  solar_t *s1 = NULL;
  for (; i < galaxyPtr; i++) {
    if (s1 == NULL)
      s1 = SL_Search(&Galaxies[i], sid1);
    if (s1 != NULL)
      break;
  }

  if (s1 == NULL)return;

  SL_Insert(&Galaxies[i], sid2);
  solar_t *s2 = SL_Search(&Galaxies[i], sid2);

  SL_Insert(&Galaxies[i], sid3);
  solar_t *s3 = SL_Search(&Galaxies[i], sid3);

  printf("C %d %d %d %d\n",sid1,distance,sid2,sid3);
  printf("sid1 Planets =\n");
  PlanetPrint(s1->planets);

  SplitBst(s1->planets, distance, &s2->planets, &s3->planets);

  planet_t *oldSent = s1->psentinel;
  planet_t *s2Head = s2->planets;
  if (s2Head != NULL && s2Head !=oldSent)  {
    s2Head->parent = s2->psentinel;
    Queue *fixPsent = makeEmptyQueue();
    Enqueue(fixPsent, s2Head);
    while (!isEmptyQ(fixPsent)) {
      planet_t *curr = Deqeueu(fixPsent);

      if (curr->lc == NULL || curr->lc == oldSent)
        curr->lc = s2->psentinel;
      else if (curr->lc != s2->psentinel)
        Enqueue(fixPsent, curr->lc);

      if (curr->rc == NULL || curr->rc == oldSent)
        curr->rc = s2->psentinel;
      else if (curr->rc != s2->psentinel)
        Enqueue(fixPsent, curr->rc);
    }
    free(fixPsent);
  } else {
    s2->planets = s2->psentinel;
  }

  planet_t *s3Head = s3->planets;
  if (s3Head != NULL && s3Head != oldSent) {
    s3Head->parent = s3->psentinel;
    Queue *fixPsent = makeEmptyQueue();
    Enqueue(fixPsent, s3Head);
    while (!isEmptyQ(fixPsent)) {
      planet_t *curr = Deqeueu(fixPsent);

      if (curr->lc == NULL || curr->lc == oldSent)
        curr->lc = s3->psentinel;
      else if (curr->lc != s3->psentinel)
        Enqueue(fixPsent, curr->lc);

      if (curr->rc == NULL || curr->rc == oldSent)
        curr->rc = s3->psentinel;
      else if (curr->rc != s3->psentinel)
        Enqueue(fixPsent, curr->rc);
    }
    free(fixPsent);
  } else {
    s3->planets = s3->psentinel;
  }

  free(oldSent);
  printf("sid2 Planets =\n");
  PlanetPrint(s2->planets);
  printf("sid3 Planets= \n");
  PlanetPrint(s3->planets);
  printf("DONE\n");

  SL_Remove(&Galaxies[i], sid1);
}

/*** Parsing Utilities ***/

void TrimLine(char *line) {
  char *start = line;
  // Trim leading whitespace
  while (*start && isspace((unsigned char)*start))
    start += 1;
  if (*start == '\0') { // whitespace-only string case
    *line = '\0';
    return;
  }
  // Trim trailing whitespace
  char *end = start + strlen(start) - 1;
  while (end > start && isspace((unsigned char)*end))
    end -= 1;
  *(end + 1) = '\0';
  // Copy the trimmed content to the original buffer (memmove used for
  // overlapping content)
  memmove(line, start, strlen(start) + 1);
}

bool IsEmptyLine(const char *line) {
  if (line == NULL || *line == '\0')
    return true;
  // check for non-whitespace characters
  for (const char *p = line; *p != '\0'; ++p)
    if (!isspace((unsigned char)*p))
      return false;
  return true;
}

void ReportOutOfBounds(const char *line, int lineIdx, int arg, int minLimit,
                       int maxLimit) {
  if ((minLimit <= arg) && (arg < maxLimit))
    return;
  fprintf(stderr, "On line %d: %s\n", lineIdx, line);
  fprintf(stderr, "argument %d out of bounds [%d, %d)\n", arg, minLimit,
          maxLimit);
  exit(EXIT_FAILURE);
}

void ReportInvalidParse(const char *line, int lineIdx, int actual,
                        int expected) {
  if (actual == expected)
    return;
  fprintf(stderr, "On line %d: %s\n", lineIdx, line);
  fprintf(stderr,
          "sscanf argument assignment error: expected %d, assigned %d\n",
          expected, actual);
  exit(EXIT_FAILURE);
}

int main(int argc, char *argv[]) {
  if (argc != 2) {
    fprintf(stderr, "Invalid number of arguments\n");
    exit(EXIT_FAILURE);
  }
  FILE *inputFile = fopen(argv[1], "r");
  if (inputFile == NULL) {
    fprintf(stderr, "fopen error (Invalid path ?)\n");
    exit(EXIT_FAILURE);
  }
#define LINE_SZ 4096
  char line[LINE_SZ] = {0};
  for (int lineIdx = 1; fgets(line, LINE_SZ, inputFile) != NULL;
       ++lineIdx) { // Read next line from input file
    line[strcspn(line, "\r\n")] = '\0';
    TrimLine(line);
    if (IsEmptyLine(line)) {
      continue; // Skip empty lines
    }
    if (line[0] == '#') {
      continue; // Skip comment lines
    }
    if (line[0] == '3') { // MAX_ID (for Bonus 2)
      const char *args = &(line[1]);
      int count = sscanf(args, "%d", &max_id_g);
      ReportInvalidParse(line, lineIdx, count, 1);
      ReportOutOfBounds(line, lineIdx, max_id_g, 0, INT_MAX);
      DebugPrint("3 %d\n", max_id_g);
      continue;
    }
    if (line[0] == 'B') {
      EventBigBang();
      continue;
    }
    if (line[0] == 'G') {
      const char *args = &(line[1]);
      int gid;
      int count = sscanf(args, "%d", &gid);
      ReportInvalidParse(line, lineIdx, count, 1);
      ReportOutOfBounds(line, lineIdx, gid, 0, INT_MAX);
      EventGalaxyCreation(gid);
      continue;
    }
    if (line[0] == 'S') {
      const char *args = &(line[1]);
      int sid, gid;
      int count = sscanf(args, "%d %d", &sid, &gid);
      ReportInvalidParse(line, lineIdx, count, 2);
      ReportOutOfBounds(line, lineIdx, sid, 0, INT_MAX);
      ReportOutOfBounds(line, lineIdx, gid, 0, INT_MAX);
      EventStarBirth(sid, gid);
      continue;
    }
    if (line[0] == 'P') {
      const char *args = &(line[1]);
      int pid, distance, sid;
      int count = sscanf(args, "%d %d %d", &pid, &distance, &sid);
      ReportInvalidParse(line, lineIdx, count, 3);
      ReportOutOfBounds(line, lineIdx, pid, 0, INT_MAX);
      ReportOutOfBounds(line, lineIdx, distance, 0, INT_MAX);
      ReportOutOfBounds(line, lineIdx, sid, 0, INT_MAX);
      EventPlanetCreation(pid, distance, sid);
      continue;
    }
    if (line[0] == 'D') {
      const char *args = &(line[1]);
      int sid, distance;
      int count = sscanf(args, "%d %d", &sid, &distance);
      ReportInvalidParse(line, lineIdx, count, 2);
      ReportOutOfBounds(line, lineIdx, sid, 0, INT_MAX);
      ReportOutOfBounds(line, lineIdx, distance, 0, INT_MAX);
      EventStarDeath(sid, distance);
      continue;
    }
    if (line[0] == 'O') {
      const char *args = &(line[1]);
      int oid, pid;
      int count = sscanf(args, "%d %d", &oid, &pid);
      ReportInvalidParse(line, lineIdx, count, 2);
      ReportOutOfBounds(line, lineIdx, oid, 0, INT_MAX);
      ReportOutOfBounds(line, lineIdx, pid, 0, INT_MAX);
      EventPlanetOrphanCrash(oid, pid);
      continue;
    }
    if (line[0] == 'L') {
      const char *args = &(line[1]);
      int pid;
      int count = sscanf(args, "%d", &pid);
      ReportInvalidParse(line, lineIdx, count, 1);
      ReportOutOfBounds(line, lineIdx, pid, 0, INT_MAX);
      EventLookupPlanet(pid);
      continue;
    }
    if (line[0] == 'K') {
      const char *args = &(line[1]);
      int oid;
      int count = sscanf(args, "%d", &oid);
      ReportInvalidParse(line, lineIdx, count, 1);
      ReportOutOfBounds(line, lineIdx, oid, 0, INT_MAX);
      EventLookupOrphanPlanet(oid);
      continue;
    }
    if (line[0] == 'H') {
      const char *args = &(line[1]);
      int sid;
      int count = sscanf(args, "%d", &sid);
      ReportInvalidParse(line, lineIdx, count, 1);
      ReportOutOfBounds(line, lineIdx, sid, 0, INT_MAX);
      EventPrintSolar(sid);
      continue;
    }
    if (line[0] == 'I') {
      const char *args = &(line[1]);
      int gid;
      int count = sscanf(args, "%d", &gid);
      ReportInvalidParse(line, lineIdx, count, 1);
      ReportOutOfBounds(line, lineIdx, gid, 0, INT_MAX);
      EventPrintOrphans(gid);
      continue;
    }
    if (line[0] == 'J') {
      const char *args = &(line[1]);
      int gid;
      int count = sscanf(args, "%d", &gid);
      ReportInvalidParse(line, lineIdx, count, 1);
      ReportOutOfBounds(line, lineIdx, gid, 0, INT_MAX);
      EventPrintGalaxy(gid);
      continue;
    }
    if (line[0] == 'U') {
      EventPrintUniverse();
      continue;
    }
    if (line[0] == 'E') {
      EventEndOfWorld();
      continue;
    }
    if (line[0] == 'C') {
      const char *args = &(line[1]);
      int sid1, distance, sid2, sid3;
      int count = sscanf(args, "%d %d %d %d", &sid1, &distance, &sid2, &sid3);
      ReportInvalidParse(line, lineIdx, count, 4);
      ReportOutOfBounds(line, lineIdx, sid1, 0, INT_MAX);
      ReportOutOfBounds(line, lineIdx, distance, 0, INT_MAX);
      ReportOutOfBounds(line, lineIdx, sid2, 0, INT_MAX);
      ReportOutOfBounds(line, lineIdx, sid3, 0, INT_MAX);
      EventBinaryStarCreation(sid1, distance, sid2, sid3);
      continue;
    }
    fprintf(stderr, "Invalid line %d: %s\n", lineIdx, line);
    exit(EXIT_FAILURE);
  }
  int err = fclose(inputFile);
  if (err != 0) {
    fprintf(stderr, "fclose error\n");
    exit(EXIT_FAILURE);
  }
  return EXIT_SUCCESS;
}